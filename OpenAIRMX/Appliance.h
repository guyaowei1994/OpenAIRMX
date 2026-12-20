#pragma once
// One owner for telemetry, command confirmations, timers and persisted preferences.
struct Appliance {
  std::array<unsigned, 6> registeredMac{};
  String signingKey;
  unsigned deviceId = 0;

  unsigned slot = 0;
  String name;
  bool registered = false, pro = false;
  Link *link = nullptr;
  uint32_t lastStatusRequest = 0;
  int rpm = -1, filters[3] = {-1,-1,-1}, pm25 = -1, co2 = -1, tvoc = -1;
  uint32_t snowAt = 0;
  bool snowSeen = false;
  unsigned waterType = 0;
  air::PowerState power;
  int control[6] = {};
  int humidity = -1, temperature = INT32_MIN, water = -1, targetHumidity = -1;
  bool externalHumidity = false, externalTemperature = false, needsCleaning = false;
  enum class Adjustment { None, Mode, Fan, Humidity, Lock, Anion, Denoise };
  Adjustment adjusting = Adjustment::None;
  int adjustmentValue = 0;
  uint32_t adjustmentSent = 0;
  const char *adjustmentResult = "";
  const char *settingsFields[7] = {"hThreshold","powerHeat","pirLock","autoShakeEnable","cleanNotify","electrolysis","electrolysisLevel"};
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
  const char *fields[6] = {"power","mode","cadr","lock","uv","anion"};

  String pref(const char *key) const {
    return slot == 0 ? String(key) : String(key) + String(slot + 1);
  }

  String model() const { return pro ? "AirPro" : "AirWater A3S"; }

  void load(unsigned index) {
    slot = index;
    String record = prefs.getString(pref("device").c_str());
    if (record.length() == 0) return;
    // The first generation stored MAC + key, with no type or ID prefix.
    if (record.startsWith("H:") || record.startsWith("P:")) {
      pro = record[0] == 'P';
      int split = record.indexOf(':',2);
      if (split < 3) return;
      deviceId = record.substring(2,split).toInt();
      if (!deviceId || deviceId > 65535) return;
      record = record.substring(split+1);
    } else if (!slot) {
      if (!air::macBytes(record.substring(0,12).c_str(), registeredMac)) return;
      deviceId = registeredMac[0] + (registeredMac[1] << 8);
    } else return;
    if (record.length() <= 12 || record.length() > 140 ||
        !air::macBytes(record.substring(0,12).c_str(), registeredMac)) return;
    signingKey = record.substring(12);
    registered = true;
    name = prefs.getString(pref("label").c_str());
    waterType = pro ? 0 : prefs.getUChar(pref("waterType").c_str(),0);
    if (waterType > 2) waterType = 0;
    String plans = prefs.getString(pref("weekly").c_str());
    if (plans.length()) decodeRules(plans, rules, ruleCount);
  }

  void renameUnit() {
    if (!allowWebRequest(true)) return;
    String label = http.arg("plain");
    label.trim();
    if (!registered || !label.length() || label.length()>48) { http.send(400,"text/plain","请输入 1 至 12 个字"); return; }
    for (char c : label) if (uint8_t(c)<32) { http.send(400); return; }
    if (prefs.putString(pref("label").c_str(),label)!=label.length()) { http.send(500); return; }
    name = label;
    http.send(200,"application/json","{}");
  }

  void clearLink() {
    if (link) {
      link->socket.stop();
      link->owner = -1;
      link = nullptr;
    }
    snowSeen = false;
    power.disconnect();
    humidity = -1;
    settingsKnown = false;
    if (adjusting != Adjustment::None) adjustmentResult = "timeout";
    adjusting = Adjustment::None;
  }

  bool fresh() {
    return link && link->session.ready && power.fresh(millis());
  }

  bool commandLink() {
    return registered && link && link->session.ready && air::matches(link->session.subscribed, air::commandTopic(pro,deviceId));
  }

  bool commandReady() {
    return fresh() && clockReady() && commandLink();
  }

  bool canRecover() {
    return commandReady() && control[1] == 5 && water > 0;
  }

  bool canControl() {
    return commandReady() && control[1] != 5 && control[1] != 4;
  }

  bool settingSnapshotReady() { return settingsKnown && millis() - settingsReceived < 300000; }

  bool busyCommand() { return power.pending() || adjusting != Adjustment::None; }

  void confirmAdjustment(bool matches) {
    if (matches && millis() - adjustmentSent < air::PowerState::commandTtl) {
      adjusting = Adjustment::None;
      adjustmentResult = "ok";
    }
  }


  void proReport(const std::string &payload, const cJSON *root, const cJSON *data) {
    if (!cJSON_IsObject(data) || payload.empty() || payload.front() != '{') return;
    size_t end = payload.rfind(",\"sig\"");
    if (end == std::string::npos || end < 1) return;
    const std::string sig = signature(payload.substr(1,end-1), signingKey);
    if (sig.empty() || payload.substr(end) != ",\"sig\":\"" + sig + "\"}") return;
    int cmd = number(root,"cmdId",0,1000);
    if (cmd == 200) {
      pm25 = number(data,"pm25",0,10000);
      co2 = number(data,"co2",0,100000);
      tvoc = number(data,"tvoc",0,1000000);
      snowAt = millis();
      snowSeen = true;
      return;
    }
    if (cmd != 210) return;
    int values[] = {number(data,"power",0,1),number(data,"mode",0,3),number(data,"cadr",0,100),
                    number(data,"heatStatus",0,1),number(data,"denoise",0,1)};
    for (int value : values) if (value < 0) { power.observed = false; return; }
    std::copy_n(values,5,control);
    rpm = number(data,"prm",0,30000);
    temperature = number(data,"t0",-80,100,INT32_MIN);
    filters[0] = number(data,"g4Percent",0,100);
    filters[1] = number(data,"carbonPercent",0,100);
    filters[2] = number(data,"hepaPercent",0,100);
    power.receive(millis(),control[0],control[1],control[2]);
    confirmAdjustment((adjusting == Adjustment::Mode && control[0] && control[1] == adjustmentValue) ||
        (adjusting == Adjustment::Fan && control[0] && !control[1] && control[2] == adjustmentValue) ||
        (adjusting == Adjustment::Denoise && control[4] == adjustmentValue));
  }

  void report(const std::string &, const std::string &payload) {
    if (payload.find('\0') != std::string::npos) return;
    cJSON *root = parse(payload.c_str());
    const cJSON *cmd = cJSON_GetObjectItemCaseSensitive(root, "cmdId");
    const cJSON *data = cJSON_GetObjectItemCaseSensitive(root, "data");
    if (pro) proReport(payload,root,data);
    else if (cJSON_IsNumber(cmd) && cmd->valuedouble == 1001 && cJSON_IsObject(data)) {
      bool valid = true;
      for (unsigned i = 0; i < 6; ++i) {
        const cJSON *v = cJSON_GetObjectItemCaseSensitive(data, fields[i]);
        int n = cJSON_IsNumber(v) ? v->valueint : -1;
        bool range = i == 1 ? (n == 0 || n == 1 || n == 2 || n == 4 || n == 5)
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

  void stateResponse() {
    if (!allowWebRequest()) return;
    bool live = fresh();
    String json = String("{\"online\":") + (live ? "true" : "false") +
      ",\"homeStatus\":\"" + homeStatus() + "\"" +
      ",\"homeIP\":\"" + (homeAddress() != IPAddress() ? homeAddress().toString() : String()) + "\"" +
      ",\"paired\":" + (registered ? "true" : "false") +
      ",\"mqtt\":" + (commandLink() ? "true" : "false") +
      ",\"refreshSupported\":" + (realProfile && !pro ? "true" : "false") +
      ",\"waterType\":" + String(waterType) +
      ",\"clock\":" + (clockReady() ? "true" : "false") +
      ",\"power\":" + (live && control[0] ? "true" : "false") +
      ",\"canControl\":" + (canControl() ? "true" : "false") +
      ",\"canRecover\":" + (canRecover() ? "true" : "false") +
      ",\"pending\":" + (busyCommand() ? "true" : "false") +
      ",\"mode\":" + (live ? String(control[1]) : String("null")) +
      ",\"fan\":" + (live ? String(control[2]) : String("null")) +
      ",\"lock\":" + (live && !pro ? String(control[3]) : String("null")) +
      ",\"anion\":" + (live && !pro ? String(control[5]) : String("null")) +
      ",\"water\":" + (live && water >= 0 ? String(water) : String("null")) +
      ",\"temperature\":" + (live && temperature != INT32_MIN ? String(temperature / (pro ? 1.0 : 100.0), 2) : String("null")) +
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
    json.remove(json.length()-1);
    json += String(",\"version\":\"") + firmwareVersion + "\",\"unit\":" + (slot+1) +
        ",\"model\":\"" + model() + "\",\"devices\":" + inventory();
    if (pro) {
      auto metric = [live](int value) { return live && value >= 0 ? String(value) : String("null"); };
      bool monitor = snowSeen && millis()-snowAt < 360000;
      json += String(",\"rpm\":") + metric(rpm) + ",\"g4\":" + metric(filters[0]) +
          ",\"carbon\":" + metric(filters[1]) + ",\"hepa\":" + metric(filters[2]) +
          ",\"heat\":" + metric(control[3]) + ",\"denoise\":" + metric(control[4]) +
          ",\"pm25\":" + metric(monitor ? pm25 : -1) + ",\"co2\":" + metric(monitor ? co2 : -1) +
          ",\"tvoc\":" + metric(monitor ? tvoc : -1);
    }
    http.send(200, "application/json", json + '}');
  }


  bool sendCommand(unsigned command, const std::string &data) {
    if (!commandLink() || !clockReady()) return false;
    std::string body = pro ? air::airProBody(command, time(nullptr), data) : air::commandBody(command, time(nullptr), data);
    std::string sig = signature(body, signingKey);
    if (sig.empty()) return false;
    if (air::publish(link->session, air::commandTopic(pro,deviceId), "{" + body + ",\"sig\":\"" + sig + "\"}")) return true;
    clearLink();
    return false;
  }

  void requestReports() {
    if (pro) {
      if (clockReady() && commandLink() && millis() - lastStatusRequest >= 15000) {
        lastStatusRequest = millis();
        sendCommand(40,"{\"frequencyTime\":2,\"durationTime\":1}");
      }
      return;
    }
    if (!waterType || !clockReady() || !commandLink() || millis() - lastStatusRequest < 10000) return;
    lastStatusRequest = millis();
    const auto data = std::string("{\"cleanTime\":") + (waterType == 1 ? "300" : "150") +
       ",\"water_type\":" + std::to_string(waterType) + ",\"frequencyTime\":600,\"durationTime\":10}";
    if (sendCommand(1008, data)) Serial.println("A3S status requested");
  }

  void enableReports() {
    if (!allowWebRequest(true)) return;
    if (pro || !registered) { http.send(409); return; }
    String input = http.arg("plain");
    if (input != "1" && input != "2") { http.send(400); return; }
    unsigned chosen = input == "1" ? 1 : 2;
    if (waterType != chosen && prefs.putUChar(pref("waterType").c_str(), chosen) != 1) { http.send(500); return; }
    waterType = chosen;
    lastStatusRequest = millis() - 10000;
    http.send(200, "application/json", "{}");
  }

  // 0 unavailable, 1 already at target, 2 waiting for device report.
  int applyPower(bool on, int mode = -1, int fan = -1, bool manualRecovery = false) {
    if (!(canControl() || (manualRecovery && canRecover())) || busyCommand()) return 0;
    if (control[1] == 5 && on) mode = 1;
    adjustmentResult = "";
    if (on == (control[0] != 0) && (mode < 0 || mode == control[1]) &&
        (fan < 0 || fan == control[2])) return 1;
    int requested[6];
    std::copy_n(control, 6, requested);
    requested[0] = on;
    if (requested[1] == 5) requested[1] = 1;
    if (mode >= 0) requested[1] = mode;
    if (fan >= 0) requested[2] = fan;
    if (pro && mode == 3) requested[2] = 100;
    if (pro ? !sendCommand(100, air::proControl(requested)) :
              !sendCommand(1000, fieldsJson(fields, requested, 6))) return 0;
    power.send(millis(), on, mode, fan);
    return 2;
  }

  void changePower() {
    if (!allowWebRequest(true)) return;
    String input = http.arg("plain");
    if (input != "0" && input != "1") { http.send(400); return; }
    int result = applyPower(input == "1", -1, -1, true);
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
    if (!(canControl() || (option == "mode" && canRecover())) || busyCommand()) { http.send(409, "text/plain", "设备状态暂不可用"); return; }

    int requested[6];
    std::copy_n(control, 6, requested);
    Adjustment next;
    bool sent = false;
    if (pro) {
      if (option == "mode" && value >= 0 && value <= 3) {
        next = Adjustment::Mode;
        requested[0] = 1;
        requested[1] = value;
        if (value == 3) requested[2] = 100;
      } else if (option == "fan" && value >= 0) {
        next = Adjustment::Fan;
        requested[0] = 1;
        requested[1] = 0;
        requested[2] = value;
      } else if (option == "denoise" && (value == 0 || value == 1)) {
        next = Adjustment::Denoise;
        requested[4] = value;
      } else { http.send(400); return; }
      sent = queueAdjustment(next,value,100,air::proControl(requested));
    } else if (option == "target" && value >= 20 && value <= 70) {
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
        const int mode = cJSON_HasObjectItem(item, "mode") ? number(item, "mode", 0, pro ? 3 : 2, -2) : -1;
        const int value = cJSON_HasObjectItem(item, "value") ? number(item, "value", 0, 100, -2) : -1;
        parsed[i] = {unsigned(minute), unsigned(days), bool(cJSON_IsTrue(on)), bool(cJSON_IsTrue(enabled)), mode, value};
      }
    }
    cJSON_Delete(root);
    if (!valid || !air::validRules(parsed, len, pro)) return false;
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
    if (prefs.putString(pref("weekly").c_str(), canonical) != canonical.length()) {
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
      http.send(409, "text/plain", "设备未开机或暂未就绪");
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
    if (!pro && rule->mode == 1 && rule->value >= 0) {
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

};
