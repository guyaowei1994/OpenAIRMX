#pragma once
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
Preferences prefs;
String homeSSID, homePassword;
bool homeChangePending = false, homeConflict = false;
uint32_t homeChangeAt = 0, homeAttemptAt = 0;
IPAddress lastHomeAddress;
const char *lastHomeStatus = "";

bool storageReady = false, running = false;
constexpr unsigned capacity = 6;
const char *requestHeaders[] = {"X-OpenAIRMX","X-OTA-Key","Content-Type"};
constexpr char firmwareVersion[] = "0.5.3";
struct Link {
  WiFiClient socket;
  air::Session session;
  air::Packet packet;
  uint32_t lastPacket = 0, channelAt = 0;
  int owner = -1;
};
Link links[capacity+1];
String inventory();
bool clockReady() { return time(nullptr) >= 1700000000; }

cJSON *parse(const char *input) { return cJSON_ParseWithOpts(input, nullptr, true); }

int number(const cJSON *data, const char *key, int low, int high, int fallback = -1) {
  const auto *value = cJSON_GetObjectItemCaseSensitive(data, key);
  if (!cJSON_IsNumber(value) || value->valuedouble != value->valueint ||
      value->valueint < low || value->valueint > high) return fallback;
  return value->valueint;
}

bool fromDeviceNetwork() { return http.client().localIP() == apIP; }

bool localClient() {
  if (!fromDeviceNetwork()) {
    const auto client = http.client();
    const IPAddress home = WiFi.localIP();
    const uint32_t mask = WiFi.subnetMask();
    if (home == IPAddress() || client.localIP() != home || !mask ||
        (uint32_t(client.remoteIP()) & mask) != (uint32_t(home) & mask)) {
      return false;
    }
  }
  return true;
}

bool allowWebRequest(bool modifying = false) {
  http.sendHeader("Cache-Control", "no-store");
  if (!localClient()) { http.send(403, "text/plain", "请连接家庭 Wi-Fi 或控制器热点"); return false; }
  if (modifying && http.header("X-OpenAIRMX") != "1") {
    http.send(403, "text/plain", "请求来源未通过验证");
    return false;
  }
  return true;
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

std::string fieldsJson(const char *const *names, const int *values, size_t length) {
  std::string data = "{";
  for (size_t i = 0; i < length; ++i) {
    if (i) data += ',';
    data += std::string("\"") + names[i] + "\":" + std::to_string(values[i]);
  }
  return data + '}';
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


std::string signature(const std::string &body, const String &key) {
  std::string signing = body + "," + key.c_str();
  unsigned char hash[16];
  if (mbedtls_md5(reinterpret_cast<const unsigned char *>(signing.data()), signing.size(), hash)) return "";
  char hex[33];
  for (unsigned i = 0; i < 16; ++i) snprintf(hex + 2*i, 3, "%02x", unsigned(hash[i]));
  return hex;
}

String quoted(const String &text) {
  cJSON *item = cJSON_CreateString(text.c_str());
  char *str = cJSON_PrintUnformatted(item);
  String result = str ? str : "\"\"";
  cJSON_free(str);
  cJSON_Delete(item);
  return result;
}

#include "Appliance.h"
#include "Fleet.h"
#include "Ota.h"
