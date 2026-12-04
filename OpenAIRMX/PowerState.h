#pragma once
#include <cstdint>

namespace air {
enum class PowerResult { Idle, Waiting, Confirmed, Timeout };

struct PowerState {
  static constexpr uint32_t stateTtl = 30000, commandTtl = 8000;
  PowerResult result = PowerResult::Idle;
  bool observed = false, on = false, requested = false;
  int requestedMode = -1, requestedFan = -1;
  uint32_t lastReport = 0, sentAt = 0;

  bool pending() const { return result == PowerResult::Waiting; }
  bool fresh(uint32_t now) const { return observed && now - lastReport < stateTtl; }
  void tick(uint32_t now) {
    if (pending() && now - sentAt >= commandTtl) result = PowerResult::Timeout;
  }
  void receive(uint32_t now, bool value, int mode = -1, int fan = -1) {
    tick(now);
    observed = true;
    lastReport = now;
    on = value;
    if (pending() && value == requested && (requestedMode < 0 || mode == requestedMode) &&
        (requestedFan < 0 || fan == requestedFan)) result = PowerResult::Confirmed;
  }
  void send(uint32_t now, bool value, int mode = -1, int fan = -1) {
    sentAt = now;
    requested = value;
    requestedMode = mode;
    requestedFan = fan;
    result = PowerResult::Waiting;
  }
  void disconnect() {
    observed = false;
    if (pending()) result = PowerResult::Timeout;
  }
  const char *label() const {
    if (result == PowerResult::Confirmed) return "ok";
    if (result == PowerResult::Timeout) return "timeout";
    return "";
  }
};
}
