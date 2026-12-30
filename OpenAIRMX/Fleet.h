#pragma once

Appliance units[capacity];

// Only the display order changes. Routes, saved schedules and links use fixed slots.
unsigned displayOrder[capacity];

struct DeviceLayout {
  unsigned order[capacity];
  String names[capacity];

  bool decode(const String &text, bool loading) {
    if (!text.length() || text.length()>1024 || strstr(text.c_str(),"\\u0000")) return false;
    cJSON *root = parse(text.c_str());
    bool valid = cJSON_IsArray(root);
    bool seen[capacity] = {};
    unsigned count = 0;
    if (valid) {
      const cJSON *item = nullptr;
      cJSON_ArrayForEach(item,root) {
        int id = number(item,"unit",1,capacity);
        const auto *label = cJSON_GetObjectItemCaseSensitive(item,"name");
        if (!cJSON_IsObject(item) || id<1 || seen[id-1] || !units[id-1].registered ||
            !cJSON_IsString(label) || strlen(label->valuestring)>48) { valid=false; break; }
        unsigned slot = id-1;
        names[slot] = label->valuestring;
        if (names[slot].length()!=strlen(label->valuestring)) { valid=false; break; }
        for (char c : names[slot]) if (uint8_t(c)<32) valid=false;
        if (!valid) break;
        names[slot].trim();
        order[count++] = slot;
        seen[slot] = true;
      }
    }
    cJSON_Delete(root);
    if (!valid || !count) return false;
    // A device may have joined since the layout was stored. Keep its old label
    // at boot, but never silently overwrite a device missed by a stale editor.
    for (auto &u : units) if (!seen[u.slot]) {
      if (u.registered && !loading) return false;
      order[count++] = u.slot;
      names[u.slot] = u.name;
    }
    return true;
  }

  void apply() const {
    for (unsigned i=0;i<capacity;++i) {
      displayOrder[i] = order[i];
      units[i].name = names[i];
    }
  }

  void commit() const {
    String json = "[";
    for (unsigned slot : order) {
      if (!units[slot].registered) continue;
      if (json.length()>1) json+=',';
      json += String("{\"unit\":")+(slot+1)+",\"name\":"+quoted(names[slot])+"}";
    }
    json += ']';
    if (prefs.getString("layout")!=json && prefs.putString("layout",json)!=json.length()) {
      http.send(500,"text/plain","保存失败，请重试"); return;
    }
    apply();
    http.send(200,"application/json","{}");
  }
};

void loadLayout() {
  for (unsigned i=0;i<capacity;++i) displayOrder[i] = i;
  DeviceLayout layout;
  if (layout.decode(prefs.getString("layout"),true)) layout.apply();
}

void saveLayout() {
  if (!allowWebRequest(true)) return;
  DeviceLayout layout;
  if (!layout.decode(http.arg("plain"),false)) {
    http.send(400,"text/plain","请检查设备名称，或刷新后重新编辑设备列表"); return;
  }
  layout.commit();
}

// Pages opened before the upgrade can still rename one device.
void Appliance::renameUnit() {
  if (!allowWebRequest(true)) return;
  String label = http.arg("plain");
  label.trim();
  if (!registered || !label.length() || label.length()>48) { http.send(400); return; }
  for (char c : label) if (uint8_t(c)<32) { http.send(400); return; }
  DeviceLayout layout;
  for (unsigned i=0;i<capacity;++i) {
    layout.order[i] = displayOrder[i];
    layout.names[i] = i==slot ? label : units[i].name;
  }
  layout.commit();
}

String inventory() {
  String result = "[";
  for (unsigned slot : displayOrder) {
    auto &u = units[slot];
    if (!u.registered) continue;
    if (result.length() > 1) result += ',';
    result += String("{\"unit\":") + (u.slot + 1) + ",\"model\":\"" + u.model() +
        "\",\"name\":" + quoted(u.name) + ",\"online\":" + (u.fresh() ? "true" : "false") + "}";
  }
  return result + ']';
}

// An old single-device bookmark may still read slot 1. Never guess the target
// of a write if there are multiple appliances, or an explicit ID is invalid.
void dispatch(void (Appliance::*method)()) {
  String id = http.arg("unit");
  if (!http.hasArg("unit")) {
    if (http.method() == HTTP_POST && units[1].registered) {
      http.send(409,"text/plain","请刷新网页，选择要控制的设备"); return;
    }
    id = "1";
  }
  if (id.length() != 1 || id[0] < '1' || id[0] >= '1'+capacity) { http.send(404); return; }
  auto &u = units[id[0]-'1'];
  if (!u.registered && (u.slot || http.method() != HTTP_GET)) { http.send(404); return; }
  (u.*method)();
}

void registerDevice(bool pro) {
  if (!fromDeviceNetwork()) { http.send(404); return; }
  String path = http.arg("path");
  if (pro && path == "eagle/GET/online") {
    http.send(200,"application/json","{\"status\":200,\"data\":{\"snow\":1,\"eagle\":1}}"); return;
  }
  String input = http.arg("params");
  if (path != (pro ? "eagle/GET/genId" : "aw/GET/genId") || input.length()>512 || !storageReady) {
    http.send(400); return;
  }
  cJSON *root = parse(input.c_str());
  const auto *type = cJSON_GetObjectItemCaseSensitive(root,"type");
  const auto *mac = cJSON_GetObjectItemCaseSensitive(root,"mac");
  const auto *key = cJSON_GetObjectItemCaseSensitive(root,"key");
  // 20 = AirWater A3S, 21 = AirWater A3S V2 (Tion Iris). Both use the humidifier
  // protocol; V2 additionally expects the electrolysis defaults in the reply.
  bool v2 = (cJSON_IsNumber(type) && type->valuedouble == 21) ||
            (cJSON_IsString(type) && !strcmp(type->valuestring,"21"));
  bool supported = pro || v2 || (cJSON_IsNumber(type) && type->valuedouble == 20) ||
                   (cJSON_IsString(type) && !strcmp(type->valuestring,"20"));
  std::array<unsigned,6> bytes{};
  String addr = cJSON_IsString(mac) ? mac->valuestring : "";
  if (pro) { addr.replace(":",""); addr.replace("-",""); }
  String secret = cJSON_IsString(key) ? key->valuestring : "";
  cJSON_Delete(root);
  if (!supported || !secret.length() || secret.length()>128 || !air::macBytes(addr.c_str(),bytes)) {
    http.send(400); return;
  }
  Appliance *target = nullptr;
  for (auto &u : units) {
    if (!u.registered && !target) target = &u;
    if (!u.registered || u.registeredMac != bytes) continue;
    if (u.pro != pro || u.signingKey != secret) { http.send(409); return; }
    target = &u;
    break;
  }
  if (!target) { http.send(507,"text/plain","设备已满"); return; }
  auto &u = *target;
  if (!u.registered) {
    unsigned id = air::allocateId(bytes,[](unsigned id) {
      for (auto &other : units) if (other.registered && other.deviceId == id) return true;
      return false;
    });
    char hex[13];
    snprintf(hex,sizeof(hex),"%02x%02x%02x%02x%02x%02x",
             bytes[0],bytes[1],bytes[2],bytes[3],bytes[4],bytes[5]);
    String record = String(pro ? "P:" : "H:") + id + ":" + hex + secret;
    if (prefs.isKey(u.pref("device").c_str()) ||
        prefs.putString(u.pref("device").c_str(),record) != record.length()) { http.send(500); return; }
    u.load(u.slot);
    if (!u.registered) { http.send(500); return; }
  }
  if (!pro && v2) {
    http.send(200,"application/json",String("{\"status\":200,\"data\":{\"awId\":") + u.deviceId +
      ",\"electrolysisLevel1OpenTime\":60,\"electrolysisLevel1OffTime\":120,"
      "\"electrolysisLevel2OpenTime\":600,\"electrolysisLevel2OffTime\":600,"
      "\"electrolysisLevel3OpenTime\":1200,\"electrolysisLevel3OffTime\":1200,"
      "\"electrolysisLevel4OpenTime\":1800,\"electrolysisLevel4OffTime\":1800}}}");
    return;
  }
  http.send(200,"application/json",String("{\"status\":200,\"data\":{\"") +
            (pro ? "eagleId" : "awId") + "\":" + u.deviceId + "}}");
}

void drop(Link &c) {
  if (c.owner >= 0) units[c.owner].clearLink();
  c.socket.stop();
  c.session = {};
  c.packet = {};
  c.owner = -1;
}

unsigned replacedSessions = 0, conflictingSessions = 0, noChannelTimeouts = 0;

bool route(Link &c, const std::string &topic, bool report) {
  if (topic.empty() || topic.find('\0') != std::string::npos) return false;
  int match = -1;
  for (auto &u : units) {
    if (!u.registered || (c.owner >= 0 && unsigned(c.owner) != u.slot)) continue;
    bool ok = report ? air::reportTopic(u.pro,u.deviceId,topic) :
                       air::matches(topic,air::commandTopic(u.pro,u.deviceId));
    if (!ok) continue;
    // An ambiguous wildcard subscription may be acknowledged, but must not
    // confer a command channel until a unique report identifies its sender.
    if (match >= 0) return !report;
    match = int(u.slot);
  }
  if (match < 0) return false;
  if (c.owner >= 0) return true;
  auto &u = units[match];
  if (u.link && u.link->socket.connected()) {
    // A reconnect can beat the previous socket's keepalive timeout. Only
    // replace it for the same peer, client and specific device topic.
    if (c.session.id.empty() || c.session.id != u.link->session.id ||
        c.socket.remoteIP() != u.link->socket.remoteIP() ||
        (!report && topic != air::commandTopic(u.pro,u.deviceId))) {
      ++conflictingSessions;
      return false;
    }
    ++replacedSessions;
  }
  if (u.link) drop(*u.link);
  c.owner = match;
  u.link = &c;
  u.lastStatusRequest = millis()-15000;
  return true;
}

// A PING is not proof that the appliance can receive status requests.
// Bound the lifetime of a refused, missing or later lost subscription.
bool missingChannel(Link &c, uint32_t now) {
  if (!c.session.ready) return false;
  if (c.owner >= 0 && !c.session.subscribed.empty()) {
    c.channelAt = now;
    return false;
  }
  return now - c.channelAt >= 20000u;
}

unsigned acceptedClients = 0;
void brokerTick() {
  WiFiClient incoming = listener.accept();
  if (incoming) {
    bool assigned = false;
    for (auto &c : links) {
      if (c.socket.connected()) continue;
      drop(c);
      c.socket = incoming;
      c.channelAt = c.lastPacket = millis();
      c.session.send = [&c](const air::Bytes &data) {
        return c.socket.write(data.data(),data.size()) == data.size();
      };
      ++acceptedClients;
      assigned = true;
      break;
    }
    if (!assigned) incoming.stop();
  }
  for (auto &c : links) {
    if (!c.session.send) continue;
    unsigned timeout = c.session.ready && c.session.keepalive ? c.session.keepalive * 1500u : 30000u;
    if (!c.socket.connected() || millis()-c.lastPacket >= timeout) { drop(c); continue; }
    if (missingChannel(c,millis())) {
      ++noChannelTimeouts;
      drop(c);
      continue;
    }
    for (int budget = 1024; budget && c.socket.available(); --budget) {
      int byte = c.socket.read();
      if (byte < 0) break;
      int done = c.packet.feed(uint8_t(byte));
      if (done < 0 || (done == 1 && !air::handle(c.session,c.packet,
          [&c](const std::string &topic,bool sending) { return route(c,topic,sending); },
          [&c](const std::string &topic,const std::string &data) {
            if (c.owner >= 0) units[c.owner].report(topic,data);
          }))) { drop(c); break; }
      if (done == 1) { c.lastPacket = millis(); c.packet = {}; }
    }
  }
}
