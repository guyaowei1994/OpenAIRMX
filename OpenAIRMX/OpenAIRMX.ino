#include "Gateway.h"

void setup() {
  Serial.begin(115200);
  storageReady = prefs.begin(storageName, false);
  if (!storageReady) { Serial.println("Preferences unavailable"); return; }
  for (unsigned i=0; i<capacity; ++i) units[i].load(i);
  loadLayout();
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
  if (!WiFi.softAP(apName, wifiPassword.c_str(), 1, 0, capacity+2)) return;
  // AP config uses its fourth address for DHCP lease start, fifth for client DNS.
  if (!WiFi.AP.config(apIP, apIP, IPAddress(255, 255, 255, 0), IPAddress(192, 168, 4, 2), apIP)
      || !dns.begin(apIP,53)) {
    Serial.println("AP network configuration failed");
    WiFi.softAPdisconnect(true);
    return;
  }
  setupOta();
  http.collectHeaders(requestHeaders, 3);
  http.on("/", HTTP_GET, [] { if (allowWebRequest()) http.send(200, "text/html; charset=utf-8", page); });
  http.on("/aw", HTTP_GET, [] { registerDevice(false); });
  http.on("/eagle", HTTP_GET, [] { registerDevice(true); });
  http.on("/api/ota", HTTP_POST, finishOta, receiveOta);
  http.on("/api/layout", HTTP_POST, saveLayout);
  http.on("/api/name", HTTP_POST, [] { dispatch(&Appliance::renameUnit); });
  http.on("/gettime", HTTP_GET, [] {
    if (!fromDeviceNetwork()) { http.send(404); return; }
    if (!clockReady()) { http.send(503); return; }
    http.send(200, "application/json", String("{\"time\":") + String((long long)time(nullptr)) + "}");
  });
  http.on("/check/airwater/washCleanNotify", HTTP_GET, [] { if (fromDeviceNetwork()) http.send(200, "application/json", "{\"status\":200}"); else http.send(404); });
  http.on("/api/health", HTTP_GET, [] {
    if (!allowWebRequest()) return;
    unsigned sessions = 0;
    for (auto &c : links) if (c.session.ready) ++sessions;
    http.send(200,"application/json",String("{\"version\":\"")+firmwareVersion+
      "\",\"slot\":\"" + esp_ota_get_running_partition()->label + "\",\"uptime\":" + (millis()/1000) +
      ",\"clients\":" + WiFi.softAPgetStationNum() + ",\"sessions\":" + sessions +
      ",\"connections\":" + acceptedClients + ",\"replaced\":" + replacedSessions +
      ",\"conflicts\":" + conflictingSessions + ",\"noChannelTimeouts\":" + noChannelTimeouts +
      ",\"clock\":" + (clockReady() ? "true}" : "false}"));
  });
  http.on("/api/state", HTTP_GET, [] { dispatch(&Appliance::stateResponse); });
  http.on("/api/home", HTTP_POST, configureHome);
  http.on("/api/time", HTTP_POST, setClock);
  http.on("/api/power", HTTP_POST, [] { dispatch(&Appliance::changePower); });
  http.on("/api/adjust", HTTP_POST, [] { dispatch(&Appliance::changeAdjustment); });
  http.on("/api/weekly", HTTP_GET, [] { dispatch(&Appliance::weeklyRead); });
  http.on("/api/weekly", HTTP_POST, [] { dispatch(&Appliance::weeklySave); });
  http.on("/api/countdown", HTTP_POST, [] { dispatch(&Appliance::setCountdown); });
  if (realProfile) http.on("/api/reports", HTTP_POST, [] { dispatch(&Appliance::enableReports); });
  http.begin();
  listener.begin();
  running = true;
  confirmBoot();
  if (homeSSID.length()) joinHome();
  Serial.printf("OpenAIRMX %s | http://%s\n",firmwareVersion,WiFi.softAPIP().toString().c_str());
  if (!realProfile) Serial.printf("Lab password %s\n",wifiPassword.c_str());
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
  otaTick();
  if (!running) { delay(250); return; }
  homeTick();
  dnsTick();
  brokerTick();
  for (auto &unit : units) {
    if (!unit.registered) continue;
    unit.power.tick(millis());
    if (realProfile) unit.requestReports();
    unit.timersTick();
  }
  http.handleClient();
  delay(2);
}
