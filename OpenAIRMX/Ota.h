#pragma once
#include <esp_ota_ops.h>
#include <esp_partition.h>

// Delay the Arduino core's automatic acceptance until the AP, storage and
// local services have been initialized. Only write the inactive application.
extern "C" bool verifyRollbackLater() { return true; }
#ifdef OPENAIRMX_REAL_A3S
constexpr char updateMarker[] = "OpenAIRMX|S3-N16R8|3M-OTA|home|v1";
#else
constexpr char updateMarker[] = "OpenAIRMX|S3-N16R8|3M-OTA|lab|v1";
#endif
String otaKey;
uint32_t rebootAt = 0;
struct Transfer {
  esp_ota_handle_t handle = 0;
  const esp_partition_t *partition = nullptr;
  size_t seen = 0, matched = 0;
  bool marked = false, ended = false;
  int error = 400;

  void cancel(int status) {
    if (handle) esp_ota_abort(handle);
    handle = 0;
    error = status;
  }
} transfer;

void setupOta() {
  otaKey = prefs.getString("otaKey");
  if (otaKey.length() != 32) {
    otaKey = randomPassword()+randomPassword();
    if (prefs.putString("otaKey",otaKey) != 32) otaKey = "";
  }
}

void confirmBoot() {
  esp_ota_img_states_t state;
  if (esp_ota_get_state_partition(esp_ota_get_running_partition(),&state) == ESP_OK &&
      state == ESP_OTA_IMG_PENDING_VERIFY) esp_ota_mark_app_valid_cancel_rollback();
}

void otaTick() {
  if (rebootAt && int32_t(millis()-rebootAt) >= 0) {
    // Send a TCP close and take the AP down before a warm restart. Some
    // appliances otherwise keep using a stale MQTT connection for minutes.
    for (auto &c : links) drop(c);
    WiFi.softAPdisconnect(true);
    delay(2500);
    ESP.restart();
  }
  if (!running && millis()>20000) {
    esp_ota_img_states_t state;
    if (esp_ota_get_state_partition(esp_ota_get_running_partition(),&state) == ESP_OK &&
        state == ESP_OTA_IMG_PENDING_VERIFY) esp_ota_mark_app_invalid_rollback_and_reboot();
  }
  // The upgrade code can only be retrieved with local USB access.
  static String line;
  while (Serial.available()) {
    int c = Serial.read();
    if (c == '\n') {
      if (line == "OTAKEY" && otaKey.length() == 32) Serial.printf("OTAKEY=%s\n",otaKey.c_str());
      if (line == "VERSION") Serial.printf("OpenAIRMX %s %s %s\n",firmwareVersion,
        esp_ota_get_running_partition()->label,homeAddress().toString().c_str());
      line = "";
    } else if (c != '\r' && line.length()<20) line += char(c);
  }
}

bool upgradeAllowed() {
  return localClient() && !rebootAt && otaKey.length()==32 &&
    http.header("X-OpenAIRMX")=="1" && http.header("X-OTA-Key")==otaKey &&
    http.header("Content-Type")=="application/octet-stream";
}

void receiveOta() {
  auto &raw = http.raw();
  auto &t = transfer;
  if (raw.status == RAW_START) {
    t.cancel(400);
    t = {};
    if (!upgradeAllowed()) { t.error = 403; return; }
    for (auto &u : units) {
      if (u.busyCommand() || u.countdownDuration || u.countdownWaiting) { t.error = 409; return; }
    }
    t.partition = esp_ota_get_next_update_partition(nullptr);
    int length = http.clientContentLength();
    if (!t.partition || t.partition == esp_ota_get_running_partition() ||
        length < 65536 || size_t(length)>t.partition->size) { t.error = 413; return; }
    t.error = 0;
    return;
  }
  if (raw.status == RAW_ABORTED) { t.cancel(400); return; }
  if (t.error) return;
  if (raw.status == RAW_END) {
    if (!t.handle || !t.marked || t.seen != size_t(http.clientContentLength())) t.cancel(422);
    else t.ended = true;
    return;
  }
  if (raw.status != RAW_WRITE || !raw.currentSize) return;
  if (!t.seen) {
    // ESP image header: chip ID 9 = S3, SHA-256 trailer required.
    if (raw.currentSize < 24 || raw.buf[0] != 0xe9 || raw.buf[12]!=9 || raw.buf[13] || raw.buf[23]!=1) {
      t.cancel(422); return;
    }
    if (esp_ota_begin(t.partition,OTA_WITH_SEQUENTIAL_WRITES,&t.handle) != ESP_OK) { t.cancel(500); return; }
  }
  for (size_t i=0; !t.marked && i<raw.currentSize; ++i) {
    char ch = char(raw.buf[i]);
    t.matched = ch == updateMarker[t.matched] ? t.matched+1 : size_t(ch==updateMarker[0]);
    t.marked = t.matched == sizeof(updateMarker)-1;
  }
  if (esp_ota_write(t.handle,raw.buf,raw.currentSize) != ESP_OK) { t.cancel(500); return; }
  t.seen += raw.currentSize;
}

void finishOta() {
  auto &t = transfer;
  http.sendHeader("Cache-Control","no-store");
  if (!upgradeAllowed()) { t.cancel(403); http.send(403,"text/plain","升级码或请求来源不正确"); return; }
  if (t.error || !t.handle || !t.ended) {
    int status = t.error ? t.error : 400;
    t.cancel(status);
    http.send(status,"text/plain",status==409 ? "请等操作完成并结束倒计时再升级" : "固件不匹配或传输失败，未切换版本");
    return;
  }
  esp_err_t result = esp_ota_end(t.handle);
  t.handle = 0;
  uint8_t actual[32], trailer[32];
  if (result != ESP_OK || esp_partition_get_sha256(t.partition,actual)!=ESP_OK ||
      esp_partition_read(t.partition,t.seen-32,trailer,32)!=ESP_OK || memcmp(actual,trailer,32) ||
      esp_ota_set_boot_partition(t.partition)!=ESP_OK) {
    http.send(422,"text/plain","固件校验失败，保留当前版本"); return;
  }
  http.send(202,"application/json","{\"restarting\":true}");
  rebootAt = millis()+1200;
}
