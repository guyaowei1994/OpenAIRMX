#include <Arduino.h>
#include <WiFiUdp.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <cJSON.h>
#include <esp_system.h>
#include <mbedtls/md5.h>
#include <sys/time.h>
#include <ctime>
#include <algorithm>

#include "Broker.h"
#include "Page.h"
#include "Protocol.h"
#include "PowerState.h"
#include "LocalDns.h"
#include "Schedule.h"

#ifdef OPENAIRMX_REAL_A3S
constexpr char apName[] = "miaoxin";
constexpr char storageName[] = "openairmx-real";
constexpr bool realProfile = true;
#else
constexpr char apName[] = "OpenAIRMX-Lab";
constexpr char storageName[] = "openairmx";
constexpr bool realProfile = false;
#endif
const IPAddress apIP(192, 168, 4, 1);
WiFiUDP dns;
WebServer http(80);
WiFiServer listener(apIP,1883);
WiFiClient device;
Preferences prefs;
air::Session session;
air::Packet packet;
std::array<unsigned, 6> registeredMac{};
String signingKey;
unsigned deviceId = 0;
String homeSSID, homePassword;
bool homeChangePending = false, homeConflict = false;
uint32_t homeChangeAt = 0, homeAttemptAt = 0;
IPAddress lastHomeAddress;
const char *lastHomeStatus = "";
bool registered = false, storageReady = false, running = false;
uint32_t lastPacket = 0, lastStatusRequest = 0;
unsigned waterType = 0;
air::PowerState power;
int control[6] = {};
int humidity = -1, temperature = INT32_MIN, water = -1, targetHumidity = -1;
bool externalHumidity = false, externalTemperature = false, needsCleaning = false;
enum class Adjustment { None, Mode, Fan, Humidity, Lock, Anion };
Adjustment adjusting = Adjustment::None;
int adjustmentValue = 0;
uint32_t adjustmentSent = 0;
const char *adjustmentResult = "";
const char *settingsFields[] = {"hThreshold","powerHeat","pirLock","autoShakeEnable","cleanNotify","electrolysis","electrolysisLevel"};
int settings[7] = {};
bool settingsKnown = false;
uint32_t settingsReceived = 0;
air::Rule rules[air::maxRules];
size_t ruleCount = 0;
int64_t lastScheduledMinute = -1, skippedMinute = -1;
int64_t weeklyTargetMinute = -1;
uint32_t countdownStart = 0;
unsigned countdownDuration = 0;
bool countdownWaiting = false, weeklyWaiting = false;
const char *countdownResult = "";
const char *weeklyResult = "";
const char *fields[] = {"power","mode","cadr","lock","uv","anion"};
const char *requestHeaders[] = {"X-OpenAIRMX"};

bool clockReady() { return time(nullptr) >= 1700000000; }

void clearLink() {
  device.stop();
  session = {};
  packet = {};
  power.disconnect();
  humidity = -1;
  settingsKnown = false;
  if (adjusting != Adjustment::None) adjustmentResult = "timeout";
  adjusting = Adjustment::None;
}

bool fresh() {
  return session.ready && power.fresh(millis());
}

bool commandLink() {
  return registered && session.ready && air::matches(session.subscribed, air::toDevice(deviceId));
}

bool canControl() {
  return fresh() && control[1] != 5 && clockReady() && commandLink();
}

cJSON *parse(const char *input) { return cJSON_ParseWithOpts(input, nullptr, true); }

int number(const cJSON *data, const char *key, int low, int high, int fallback = -1) {
  const auto *value = cJSON_GetObjectItemCaseSensitive(data, key);
  if (!cJSON_IsNumber(value) || value->valuedouble != value->valueint ||
      value->valueint < low || value->valueint > high) return fallback;
  return value->valueint;
}

bool settingSnapshotReady() { return settingsKnown && millis() - settingsReceived < 300000; }

bool busyCommand() { return power.pending() || adjusting != Adjustment::None; }

void confirmAdjustment(bool matches) {
  if (matches && millis() - adjustmentSent < air::PowerState::commandTtl) {
    adjusting = Adjustment::None;
    adjustmentResult = "ok";
  }
}

void report(const std::string &, const std::string &payload) {
  if (payload.find('\0') != std::string::npos) return;
  cJSON *root = parse(payload.c_str());
  const cJSON *cmd = cJSON_GetObjectItemCaseSensitive(root, "cmdId");
  const cJSON *data = cJSON_GetObjectItemCaseSensitive(root, "data");
  if (cJSON_IsNumber(cmd) && cmd->valuedouble == 1001 && cJSON_IsObject(data)) {
    bool valid = true;
    for (unsigned i = 0; i < 6; ++i) {
      const cJSON *v = cJSON_GetObjectItemCaseSensitive(data, fields[i]);
      int n = cJSON_IsNumber(v) ? v->valueint : -1;
      bool range = i == 1 ? (n == 0 || n == 1 || n == 2 || n == 5)
                          : i == 2 ? (n >= 0 && n <= 100) : (n == 0 || n == 1);
      if (!range || v->valuedouble != n) {
        valid = false;
        break;
      }
      control[i] = n;
    }
    const bool remote = number(data, "gooseOnline", 0, 1) == 1 ||
      cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(data, "gooseOnline"));
    const int remoteHumidity = remote ? number(data, "h", 10, 10000) : -1;
    const int remoteTemp = remote ? number(data, "t", -5000, 10000, INT32_MIN) : INT32_MIN;
    externalHumidity = remoteHumidity >= 0;
    externalTemperature = remoteTemp != INT32_MIN;
    humidity = externalHumidity ? remoteHumidity : number(data, "h0", 10, 10000);
    temperature = externalTemperature ? remoteTemp : number(data, "t0", -5000, 10000, INT32_MIN);
    water = number(data, "water", 0, 120);
    targetHumidity = number(data, "hThreshold", 1, 100);
    needsCleaning = number(data, "isNeedClean", 0, 1) == 1 ||
      cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(data, "isNeedClean"));
    if (valid) {
      if (!power.observed) Serial.println("A3S status received");
      power.receive(millis(), control[0] != 0, control[1], control[2]);
      confirmAdjustment((adjusting == Adjustment::Mode && control[1] == adjustmentValue) ||
        (adjusting == Adjustment::Fan && control[1] == 0 && control[2] == adjustmentValue) ||
        (adjusting == Adjustment::Lock && control[3] == adjustmentValue) ||
        (adjusting == Adjustment::Anion && control[5] == adjustmentValue) ||
        (adjusting == Adjustment::Humidity && targetHumidity == adjustmentValue));
    }
    else power.observed = false;
  } else if (cJSON_IsNumber(cmd) && cmd->valuedouble == 1003 && cJSON_IsObject(data)) {
    settingsKnown = true;
    for (size_t i = 0; i < 7; ++i) {
      settings[i] = number(data, settingsFields[i], 0, i == 0 ? 100 : 255);
      if (settings[i] < 0 && i > 0) {
        const auto *value = cJSON_GetObjectItemCaseSensitive(data, settingsFields[i]);
        if (cJSON_IsBool(value)) settings[i] = cJSON_IsTrue(value);
      }
      if (settings[i] < 0) settingsKnown = false;
    }
    if (settingsKnown) {
      settingsReceived = millis();
      if (settings[0] > 0) {
        targetHumidity = settings[0];
        confirmAdjustment(adjusting == Adjustment::Humidity && targetHumidity == adjustmentValue);
      }
    }
  }
  cJSON_Delete(root);
}

void brokerTick() {
  WiFiClient incoming = listener.accept();
  if (incoming) {
    if (device.connected() || !registered) incoming.stop();
    else {
      clearLink();
      device = incoming;
      lastPacket = millis();
      session.send = [](const air::Bytes &data) {
        return device.write(data.data(), data.size()) == data.size();
      };
    }
  }
  if (!device.connected()) {
    if (session.send) clearLink();
    return;
  }
  unsigned timeout = session.ready && session.keepalive ? session.keepalive * 1500u : 10000u;
  if ((!session.ready || session.keepalive) && millis() - lastPacket >= timeout) {
    clearLink();
    return;
  }
  for (int budget = 1024; budget > 0 && device.available(); --budget) {
    int byte = device.read();
    if (byte < 0) break;
    int read = packet.feed(uint8_t(byte));
    if (read < 0 || (read == 1 && !air::handle(session, packet,
        [](const std::string &topic, bool sending) {
          if (sending) return topic == air::fromDevice(deviceId);
          bool accepted = air::matches(topic, air::toDevice(deviceId));
          Serial.println(accepted ? "A3S command subscription accepted" : "A3S command subscription ignored");
          return accepted;
        }, report))) {
      clearLink();
      return;
    }
    if (read == 1) {
      lastPacket = millis();
      packet = {};
    }
  }
}

bool fromDeviceNetwork() { return http.client().localIP() == apIP; }

bool allowWebRequest(bool modifying = false) {
  http.sendHeader("Cache-Control", "no-store");
  if (!fromDeviceNetwork()) {
    const auto client = http.client();
    const IPAddress home = WiFi.localIP();
    const uint32_t mask = WiFi.subnetMask();
    if (home == IPAddress() || client.localIP() != home || !mask ||
        (uint32_t(client.remoteIP()) & mask) != (uint32_t(home) & mask)) {
      http.send(403, "text/plain", "请连接家庭 Wi-Fi 或控制器热点");
      return false;
    }
  }
  if (modifying && http.header("X-OpenAIRMX") != "1") {
    http.send(403, "text/plain", "请求来源未通过验证");
    return false;
  }
  return true;
}

void registerDevice() {
  if (!fromDeviceNetwork()) { http.send(404); return; }
  String input = http.arg("params");
  if (http.arg("path") != "aw/GET/genId" || input.length() > 512 || !storageReady) {
    http.send(400);
    return;
  }
  cJSON *root = parse(input.c_str());
  const cJSON *type = cJSON_GetObjectItemCaseSensitive(root, "type");
  const cJSON *mac = cJSON_GetObjectItemCaseSensitive(root, "mac");
  const cJSON *key = cJSON_GetObjectItemCaseSensitive(root, "key");
  std::array<unsigned, 6> bytes{};
  bool a3s = (cJSON_IsNumber(type) && type->valuedouble == 20)
             || (cJSON_IsString(type) && std::string(type->valuestring) == "20");
  bool good = a3s && cJSON_IsString(key) && cJSON_IsString(mac) &&
              strlen(key->valuestring) >= 1 && strlen(key->valuestring) <= 128 &&
              air::macBytes(mac->valuestring, bytes);
  String candidate = good ? key->valuestring : "";
  cJSON_Delete(root);
  if (!good) { http.send(400); return; }
  if (registered && (bytes != registeredMac || candidate != signingKey)) {
    http.send(409);
    return;
  }
  unsigned id = bytes[0] + (bytes[1] << 8);
  if (!registered) {
    // Commit MAC and key together, so an interrupted write cannot mismatch them.
    char hex[13];
    snprintf(hex, sizeof(hex), "%02x%02x%02x%02x%02x%02x",
             bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5]);
    String record = String(hex) + candidate;
    if (prefs.putString("device", record) != record.length()) { http.send(500); return; }
    registeredMac = bytes;
    signingKey = candidate;
    deviceId = id;
    registered = true;
    Serial.println("A3S registered");
  }
  http.send(200, "application/json", String("{\"status\":200,\"data\":{\"awId\":") + id + "}}");
}

IPAddress homeAddress() {
  return !homeChangePending && !homeConflict && WiFi.status() == WL_CONNECTED ? WiFi.localIP() : IPAddress();
}

const char *homeStatus() {
  if (!homeSSID.length()) return "unconfigured";
  if (homeConflict) return "conflict";
  if (homeAddress() != IPAddress()) return "connected";
  if (homeChangePending || millis() - homeAttemptAt < 25000u) return "connecting";
  switch (WiFi.status()) {
    case WL_NO_SSID_AVAIL: return "not_found";
    case WL_CONNECT_FAILED: return "rejected";
    default: return "timeout";
  }
}

void stateResponse() {
  if (!allowWebRequest()) return;
  bool live = fresh();
  String json = String("{\"online\":") + (live ? "true" : "false") +
    ",\"homeStatus\":\"" + homeStatus() + "\"" +
    ",\"homeIP\":\"" + (homeAddress() != IPAddress() ? homeAddress().toString() : String()) + "\"" +
    ",\"paired\":" + (registered ? "true" : "false") +
    ",\"mqtt\":" + (commandLink() ? "true" : "false") +
    ",\"refreshSupported\":" + (realProfile ? "true" : "false") +
    ",\"waterType\":" + String(waterType) +
    ",\"clock\":" + (clockReady() ? "true" : "false") +
    ",\"power\":" + (live && control[0] ? "true" : "false") +
    ",\"canControl\":" + (canControl() ? "true" : "false") +
    ",\"pending\":" + (busyCommand() ? "true" : "false") +
    ",\"mode\":" + (live ? String(control[1]) : String("null")) +
    ",\"fan\":" + (live ? String(control[2]) : String("null")) +
    ",\"lock\":" + (live ? String(control[3]) : String("null")) +
    ",\"anion\":" + (live ? String(control[5]) : String("null")) +
    ",\"water\":" + (live && water >= 0 ? String(water) : String("null")) +
    ",\"temperature\":" + (live && temperature != INT32_MIN ? String(temperature / 100.0, 2) : String("null")) +
    ",\"externalHumidity\":" + (live && externalHumidity ? "true" : "false") +
    ",\"externalTemperature\":" + (live && externalTemperature ? "true" : "false") +
    ",\"needsCleaning\":" + (live && needsCleaning ? "true" : "false") +
    ",\"target\":" + (live && targetHumidity >= 0 ? String(targetHumidity) : String("null")) +
    ",\"canSetTarget\":" + (canControl() && settingSnapshotReady() ? "true" : "false") +
    ",\"countdown\":" + (countdownDuration ? String(air::remainingSeconds(millis(), countdownStart, countdownDuration)) : String("null")) +
    ",\"countdownMinutes\":" + String(countdownDuration / 60) +
    ",\"countdownResult\":\"" + countdownResult + "\"" +
    ",\"weeklyResult\":\"" + weeklyResult + "\"" +
    ",\"humidity\":" + (live && humidity >= 0 ? String(humidity / 100.0, 2) : String("null")) +
    ",\"result\":\"" + (adjustmentResult[0] ? adjustmentResult : power.label()) + "\"}";
  http.send(200, "application/json", json);
}

void setClock() {
  if (!allowWebRequest(true)) return;
  String input = http.arg("plain");
  if (input.length() != 10 || input[0] < '1' || input[0] > '9') { http.send(400); return; }
  for (char ch : input) if (ch < '0' || ch > '9') { http.send(400); return; }
  auto stamp = strtoll(input.c_str(), nullptr, 10);
  if (stamp < 1700000000LL || stamp > 4102444800LL) { http.send(400); return; }
  if (!clockReady()) {
    timeval now{time_t(stamp), 0};
    if (settimeofday(&now, nullptr)) { http.send(500); return; }
  }
  http.send(200, "application/json", "{}");
}

bool sendCommand(unsigned command, const std::string &data) {
  std::string body = air::commandBody(command, time(nullptr), data);
  std::string signing = body + "," + signingKey.c_str();
  unsigned char hash[16];
  if (mbedtls_md5(reinterpret_cast<const unsigned char *>(signing.data()), signing.size(), hash)) return false;
  char hex[33];
  for (unsigned i = 0; i < 16; ++i) snprintf(hex + 2*i, 3, "%02x", unsigned(hash[i]));
  if (air::publish(session, air::toDevice(deviceId), "{" + body + ",\"sig\":\"" + hex + "\"}")) return true;
  clearLink();
  return false;
}

void requestReports() {
  if (!waterType || !clockReady() || !commandLink() || millis() - lastStatusRequest < 10000) return;
  lastStatusRequest = millis();
  const auto data = std::string("{\"cleanTime\":") + (waterType == 1 ? "300" : "150") +
     ",\"water_type\":" + std::to_string(waterType) + ",\"frequencyTime\":600,\"durationTime\":10}";
  if (sendCommand(1008, data)) Serial.println("A3S status requested");
}

void enableReports() {
  if (!allowWebRequest(true)) return;
  String input = http.arg("plain");
  if (input != "1" && input != "2") { http.send(400); return; }
  unsigned chosen = input == "1" ? 1 : 2;
  if (waterType != chosen && prefs.putUChar("waterType", chosen) != 1) { http.send(500); return; }
  waterType = chosen;
  lastStatusRequest = millis() - 10000;
  http.send(200, "application/json", "{}");
}

std::string fieldsJson(const char *const *names, const int *values, size_t length) {
  std::string data = "{";
  for (size_t i = 0; i < length; ++i) {
    if (i) data += ',';
    data += std::string("\"") + names[i] + "\":" + std::to_string(values[i]);
  }
  return data + '}';
}

// 0 unavailable, 1 already at target, 2 waiting for device report.
int applyPower(bool on, int mode = -1, int fan = -1) {
  if (!canControl() || busyCommand()) return 0;
  adjustmentResult = "";
  if (on == (control[0] != 0) && (mode < 0 || mode == control[1]) &&
      (fan < 0 || fan == control[2])) return 1;
  int requested[6];
  std::copy_n(control, 6, requested);
  requested[0] = on;
  if (mode >= 0) requested[1] = mode;
  if (fan >= 0) requested[2] = fan;
  if (!sendCommand(1000, fieldsJson(fields, requested, 6))) return 0;
  power.send(millis(), on, mode, fan);
  return 2;
}

void changePower() {
  if (!allowWebRequest(true)) return;
  String input = http.arg("plain");
  if (input != "0" && input != "1") { http.send(400); return; }
  int result = applyPower(input == "1");
  if (!result) { http.send(409, "text/plain", "设备状态暂不可用"); return; }
  countdownDuration = 0;
  countdownResult = "";
  http.send(result == 2 ? 202 : 200, "application/json", "{}");
}

bool queueAdjustment(Adjustment kind, int value, unsigned command, const std::string &json) {
  if (!sendCommand(command, json)) return false;
  adjusting = kind;
  adjustmentValue = value;
  adjustmentSent = millis();
  adjustmentResult = "";
  return true;
}

bool applyTarget(int value) {
  int updated[7];
  std::copy_n(settings, 7, updated);
  updated[0] = value;
  return queueAdjustment(Adjustment::Humidity, value, 1002, fieldsJson(settingsFields, updated, 7));
}

void changeAdjustment() {
  if (!allowWebRequest(true)) return;
  String input = http.arg("plain");
  if (input.length() > 128) { http.send(400); return; }
  cJSON *json = parse(input.c_str());
  const auto *kind = cJSON_GetObjectItemCaseSensitive(json,"kind");
  String option = cJSON_IsString(kind) ? kind->valuestring : "";
  const int value = number(json,"value",0,100);
  cJSON_Delete(json);
  if (!canControl() || busyCommand()) { http.send(409, "text/plain", "设备状态暂不可用"); return; }

  int requested[6];
  std::copy_n(control, 6, requested);
  Adjustment next;
  bool sent = false;
  if (option == "target" && value >= 20 && value <= 70) {
    if (!settingSnapshotReady()) {
      http.send(409, "text/plain", "还没收到完整的设备设置");
      return;
    }
    sent = applyTarget(value);
  } else {
    if (option == "mode" && value >= 0 && value <= 2) {
      requested[1] = value;
      next = Adjustment::Mode;
    } else if (option == "fan" && value >= 0) {
      requested[1] = 0;
      requested[2] = value;
      next = Adjustment::Fan;
    } else if (option == "lock" && value >= 0 && value <= 1) {
      requested[3] = value;
      next = Adjustment::Lock;
    } else if (option == "anion" && value >= 0 && value <= 1) {
      requested[5] = value;
      next = Adjustment::Anion;
    } else { http.send(400); return; }
    sent = queueAdjustment(next, value, 1000, fieldsJson(fields, requested, 6));
  }
  if (!sent) { http.send(503, "text/plain", "未能发送指令"); return; }
  http.send(202, "application/json", "{}");
}

bool decodeRules(const String &input, air::Rule *out, size_t &count) {
  if (input.length() > 2048) return false;
  cJSON *root = parse(input.c_str());
  const int len = cJSON_IsArray(root) ? cJSON_GetArraySize(root) : -1;
  bool valid = len >= 0 && len <= int(air::maxRules);
  air::Rule parsed[air::maxRules];
  if (valid) {
    for (int i = 0; i < len; ++i) {
      const auto *item = cJSON_GetArrayItem(root, i);
      int minute = number(item,"minute",0,1439);
      int days = number(item,"days",1,127);
      const auto *on = cJSON_GetObjectItemCaseSensitive(item,"on");
      const auto *enabled = cJSON_GetObjectItemCaseSensitive(item,"enabled");
      if (minute < 0 || days < 0 || !cJSON_IsBool(on) || !cJSON_IsBool(enabled)) {
        valid = false;
        break;
      }
      const int mode = cJSON_HasObjectItem(item, "mode") ? number(item, "mode", 0, 2, -2) : -1;
      const int value = cJSON_HasObjectItem(item, "value") ? number(item, "value", 0, 100, -2) : -1;
      parsed[i] = {unsigned(minute), unsigned(days), cJSON_IsTrue(on), cJSON_IsTrue(enabled), mode, value};
    }
  }
  cJSON_Delete(root);
  if (!valid || !air::validRules(parsed, len)) return false;
  count = len;
  std::copy_n(parsed, count, out);
  return true;
}

String encodeRules(const air::Rule *items, size_t count) {
  String json = "[";
  for (size_t i = 0; i < count; ++i) {
    if (i) json += ',';
    const auto &item = items[i];
    json += String("{\"minute\":") + item.minute + ",\"days\":" + item.days +
      ",\"on\":" + (item.on ? "true" : "false") + ",\"enabled\":" + (item.enabled ? "true" : "false");
    if (item.mode >= 0) json += String(",\"mode\":") + item.mode;
    if (item.value >= 0) json += String(",\"value\":") + item.value;
    json += '}';
  }
  return json + ']';
}

void weeklyRead() {
  if (allowWebRequest()) http.send(200, "application/json", encodeRules(rules, ruleCount));
}

void weeklySave() {
  if (!allowWebRequest(true)) return;
  air::Rule updated[air::maxRules];
  size_t count = 0;
  if (!decodeRules(http.arg("plain"), updated, count)) {
    http.send(400, "text/plain", "请检查时间、星期及同一时刻是否有冲突设置");
    return;
  }
  String canonical = encodeRules(updated, count);
  if (prefs.putString("weekly", canonical) != canonical.length()) {
    http.send(500, "text/plain", "定时保存失败");
    return;
  }
  std::copy_n(updated, count, rules);
  ruleCount = count;
  // An edit is effective from the next minute, never retroactively.
  if (clockReady()) lastScheduledMinute = time(nullptr) / 60;
  skippedMinute = -1;
  weeklyTargetMinute = -1;
  weeklyResult = "";
  http.send(200, "application/json", canonical);
}

void setCountdown() {
  if (!allowWebRequest(true)) return;
  const String input = http.arg("plain");
  unsigned minutes = input == "30" ? 30 : input == "60" ? 60 : input == "120" ? 120 : 0;
  if (!minutes && input != "0") { http.send(400); return; }
  if (countdownWaiting || (minutes && (!canControl() || !control[0]))) {
    http.send(409, "text/plain", "加湿器未开机或暂未就绪");
    return;
  }
  countdownDuration = minutes * 60;
  countdownStart = millis();
  countdownResult = "";
  http.send(200, "application/json", "{}");
}

void timersTick() {
  const uint32_t now = millis();
  if (adjusting != Adjustment::None && now - adjustmentSent >= air::PowerState::commandTtl) {
    adjusting = Adjustment::None;
    adjustmentResult = "timeout";
  }
  if (weeklyWaiting && !power.pending()) {
    weeklyWaiting = false;
    weeklyResult = power.result == air::PowerResult::Confirmed ? "" : "failed";
  }
  if (countdownWaiting && !power.pending()) {
    countdownWaiting = false;
    countdownResult = power.result == air::PowerResult::Confirmed ? "done" : "failed";
  }
  const int64_t minute = clockReady() ? time(nullptr) / 60 : -1;
  if (countdownDuration && !air::remainingSeconds(now, countdownStart, countdownDuration)) {
    const int outcome = applyPower(false);
    if (!outcome && now - countdownStart - countdownDuration * 1000u < 30000u) return;
    countdownDuration = 0;
    countdownWaiting = outcome == 2;
    countdownResult = outcome == 2 ? "waiting" : outcome == 1 ? "done" : "failed";
    // Countdown off wins if a weekly on is due in the same minute.
    if (minute >= 0) lastScheduledMinute = minute;
    return;
  }
  if (skippedMinute >= 0 && skippedMinute != minute) {
    weeklyResult = "missed";
    skippedMinute = -1;
  }
  if (minute < 0 || minute == lastScheduledMinute || countdownWaiting) return;
  const auto *rule = air::scheduledRule(rules, ruleCount, time(nullptr));
  if (!rule) return;
  if (rule->mode == 1 && rule->value >= 0) {
    if (weeklyTargetMinute == minute) {
      if (busyCommand()) return;
      if (targetHumidity != rule->value || strcmp(adjustmentResult, "ok")) {
        lastScheduledMinute = minute;
        skippedMinute = -1;
        weeklyResult = "failed";
        return;
      }
    } else if (targetHumidity != rule->value) {
      if (canControl() && !busyCommand() && settingSnapshotReady() && applyTarget(rule->value)) {
        weeklyTargetMinute = minute;
      }
      skippedMinute = minute;
      weeklyResult = "waiting";
      return;
    }
  }
  const int outcome = applyPower(rule->on, rule->mode, rule->mode == 0 ? rule->value : -1);
  if (outcome) {
    lastScheduledMinute = minute;
    skippedMinute = -1;
    weeklyWaiting = outcome == 2;
    weeklyResult = "";
  } else if (skippedMinute != minute) {
    skippedMinute = minute;
    weeklyResult = "waiting";
  }
}

bool readHome(const String &record, String &ssid, String &password) {
  if (record.length() > 640) return false;
  cJSON *root = parse(record.c_str());
  const auto *network = cJSON_GetObjectItemCaseSensitive(root, "ssid");
  const auto *secret = cJSON_GetObjectItemCaseSensitive(root, "password");
  bool valid = cJSON_IsString(network) && cJSON_IsString(secret);
  if (valid) {
    ssid = network->valuestring;
    password = secret->valuestring;
    valid = ssid.length() >= 1 && ssid.length() <= 32 && ssid != apName &&
            (password.length() == 0 || (password.length() >= 8 && password.length() <= 63));
  }
  cJSON_Delete(root);
  return valid;
}

void configureHome() {
  if (!allowWebRequest(true)) return;
  if (!fromDeviceNetwork()) { http.send(403, "text/plain", "请从控制器热点修改家庭 Wi-Fi"); return; }
  String input = http.arg("plain"), ssid, password;
  if (input == "clear") {
    if (prefs.isKey("homeWifi") && !prefs.remove("homeWifi")) { http.send(500); return; }
  } else {
    if (!readHome(input, ssid, password)) {
      http.send(400, "text/plain", "请检查 Wi-Fi 名称和密码。请填写家庭 Wi-Fi 名称。");
      return;
    }
    if (prefs.putString("homeWifi", input) != input.length()) { http.send(500); return; }
  }
  homeSSID = ssid;
  homePassword = password;
  homeChangePending = true;
  homeChangeAt = millis();
  http.send(202, "application/json", "{}");
}

void joinHome() {
  WiFi.persistent(false);
  WiFi.disconnect(false, false);
  homeConflict = false;
  homeAttemptAt = millis();
  if (!homeSSID.length()) {
    WiFi.mode(WIFI_AP);
    return;
  }
  WiFi.mode(WIFI_AP_STA);
  WiFi.setHostname("openairmx");
  WiFi.setAutoReconnect(true);
  WiFi.begin(homeSSID.c_str(), homePassword.length() ? homePassword.c_str() : nullptr);
}

void homeTick() {
  if (homeChangePending && millis() - homeChangeAt >= 750) {
    homeChangePending = false;
    joinHome();
  }
  if (!homeChangePending && WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress()) {
    const uint32_t ip = WiFi.localIP();
    const uint32_t mask = WiFi.subnetMask();
    const uint32_t hotspot = apIP;
    const uint32_t hotspotMask = IPAddress(255,255,255,0);
    if ((ip & mask) == (hotspot & mask) || (ip & hotspotMask) == (hotspot & hotspotMask)) {
      WiFi.mode(WIFI_AP);
      homeConflict = true;
    }
  }
  const auto address = homeAddress();
  const char *status = homeStatus();
  if (address != lastHomeAddress || strcmp(status, lastHomeStatus)) {
    lastHomeAddress = address;
    lastHomeStatus = status;
    Serial.printf("Home Wi-Fi: %s%s%s\n", status, address != IPAddress() ? " " : "",
                  address != IPAddress() ? address.toString().c_str() : "");
  }
}

String randomPassword() {
  char value[17];
  snprintf(value, sizeof(value), "%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random());
  return value;
}

void setup() {
  Serial.begin(115200);
  storageReady = prefs.begin(storageName, false);
  if (!storageReady) { Serial.println("Preferences unavailable"); return; }
  waterType = prefs.getUChar("waterType", 0);
  if (waterType > 2) waterType = 0;
  String plans = prefs.getString("weekly");
  if (plans.length()) decodeRules(plans, rules, ruleCount);
  String record = prefs.getString("device");
  if (record.length() > 12 && record.length() <= 140 &&
      air::macBytes(record.substring(0, 12).c_str(), registeredMac)) {
    deviceId = registeredMac[0] + (registeredMac[1] << 8);
    signingKey = record.substring(12);
    registered = true;
  }

  readHome(prefs.getString("homeWifi"), homeSSID, homePassword);
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  String wifiPassword = prefs.getString("wifi");
  if (wifiPassword.length() != 16) {
    wifiPassword = randomPassword();
    prefs.putString("wifi", wifiPassword);
  }
#ifdef OPENAIRMX_REAL_A3S
  // Factory provisioning credentials expected by the A3S, per the upstream README.
  wifiPassword = "miaoxin666";
#endif
  if (!WiFi.softAP(apName, wifiPassword.c_str())) return;
  // AP config uses its fourth address for DHCP lease start, fifth for client DNS.
  if (!WiFi.AP.config(apIP, apIP, IPAddress(255, 255, 255, 0), IPAddress(192, 168, 4, 2), apIP)
      || !dns.begin(apIP,53)) {
    Serial.println("AP network configuration failed");
    WiFi.softAPdisconnect(true);
    return;
  }
  http.collectHeaders(requestHeaders, 1);
  http.on("/", HTTP_GET, [] { if (allowWebRequest()) http.send(200, "text/html; charset=utf-8", page); });
  http.on("/aw", HTTP_GET, registerDevice);
  http.on("/gettime", HTTP_GET, [] {
    if (!fromDeviceNetwork()) { http.send(404); return; }
    if (!clockReady()) { http.send(503); return; }
    http.send(200, "application/json", String("{\"time\":") + String((long long)time(nullptr)) + "}");
  });
  http.on("/check/airwater/washCleanNotify", HTTP_GET, [] { if (fromDeviceNetwork()) http.send(200, "application/json", "{\"status\":200}"); else http.send(404); });
  http.on("/api/state", HTTP_GET, stateResponse);
  http.on("/api/home", HTTP_POST, configureHome);
  http.on("/api/time", HTTP_POST, setClock);
  http.on("/api/power", HTTP_POST, changePower);
  http.on("/api/adjust", HTTP_POST, changeAdjustment);
  http.on("/api/weekly", HTTP_GET, weeklyRead);
  http.on("/api/weekly", HTTP_POST, weeklySave);
  http.on("/api/countdown", HTTP_POST, setCountdown);
  if (realProfile) http.on("/api/reports", HTTP_POST, enableReports);
  http.begin();
  listener.begin();
  running = true;
  if (homeSSID.length()) joinHome();
  Serial.printf("SSID %s | Wi-Fi password %s | http://%s\n", apName,
                wifiPassword.c_str(), WiFi.softAPIP().toString().c_str());
  Serial.printf("Chip %s | Flash %lu | PSRAM %lu\n", ESP.getChipModel(), (unsigned long)ESP.getFlashChipSize(),
                (unsigned long)ESP.getPsramSize());
}

void dnsTick() {
  int size = dns.parsePacket();
  if (size <= 0) return;
  if (size > 512) {
    while (dns.available()) dns.read();
    return;
  }
  air::Bytes input(size);
  if (dns.read(input.data(), input.size()) != size) return;
  auto reply = air::dnsReply(input);
  if (!reply.empty() && dns.beginPacket(dns.remoteIP(), dns.remotePort())) {
    dns.write(reply.data(), reply.size());
    dns.endPacket();
  }
}

void loop() {
  if (!running) { delay(250); return; }
  homeTick();
  dnsTick();
  power.tick(millis());
  brokerTick();
  if (realProfile) requestReports();
  timersTick();
  http.handleClient();
  delay(2);
}
