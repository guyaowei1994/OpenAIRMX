#pragma once
#include <cstddef>
#include <cstdint>

namespace air {
constexpr unsigned maxRules = 12;
struct Rule {
  unsigned minute = 0;  // Asia/Shanghai, UTC+8
  unsigned days = 0;    // bit 0 = Monday
  bool on = false;
  bool enabled = false;
  int mode = -1;  // -1 = keep current, 0 = manual, 1 = automatic, 2 = quiet
  int value = -1; // manual fan percentage or automatic target humidity
};

inline bool validStart(const Rule &rule, bool pro = false) {
  if (rule.mode == -1) return rule.value == -1;
  if (!rule.on) return false;
  if (rule.mode == 0) return rule.value >= 0 && rule.value <= 100;
  if (pro) return (rule.mode >= 1 && rule.mode <= 3) && rule.value == -1;
  if (rule.mode == 1) return rule.value == -1 ||
    (rule.value >= 40 && rule.value <= 60 && rule.value % 5 == 0);
  return rule.mode == 2 && rule.value == -1;
}

inline bool validRules(const Rule *rules, size_t count, bool pro = false) {
  if (count > maxRules) return false;
  for (size_t i = 0; i < count; ++i) {
    const auto &rule = rules[i];
    if (rule.minute >= 1440 || !rule.days || rule.days > 127 || !validStart(rule, pro)) return false;
    for (size_t j = 0; j < i; ++j) {
      const auto &other = rules[j];
      if (rule.enabled && other.enabled && rule.minute == other.minute && (rule.days & other.days) &&
          (rule.on != other.on || rule.mode != other.mode || rule.value != other.value)) return false;
    }
  }
  return true;
}

inline const Rule *scheduledRule(const Rule *rules, size_t count, int64_t unixSeconds) {
  const int64_t localMinute = unixSeconds / 60 + 8 * 60;
  const unsigned minute = localMinute % 1440;
  const unsigned day = (localMinute / 1440 + 3) % 7;  // Unix epoch Thursday
  for (size_t i = 0; i < count; ++i) {
    const auto &rule = rules[i];
    if (rule.enabled && rule.minute == minute && (rule.days & (1u << day))) return &rule;
  }
  return nullptr;
}

inline unsigned remainingSeconds(uint32_t now, uint32_t started, unsigned duration) {
  const uint32_t elapsed = now - started;
  return elapsed >= duration * 1000u ? 0 : (duration * 1000u - elapsed + 999u) / 1000u;
}
}
