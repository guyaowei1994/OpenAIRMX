#pragma once
#include <array>
#include <string>

namespace air {
inline std::string fromDevice(unsigned id) { return "airwater/01/0/1/1/" + std::to_string(id); }
inline std::string toDevice(unsigned id) { return "airwater/01/1/0/1/" + std::to_string(id); }

inline bool macBytes(std::string mac, std::array<unsigned, 6> &bytes) {
  if (mac.empty() || mac.size() > 12) return false;
  mac.insert(0, 12 - mac.size(), '0');
  for (size_t i = 0; i < 12; ++i) {
    char c = mac[i];
    unsigned digit;
    if (c >= '0' && c <= '9') digit = c - '0';
    else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
    else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
    else return false;
    bytes[i / 2] = (i % 2 ? bytes[i / 2] * 16 : 0) + digit;
  }
  return true;
}

inline std::string commandBody(unsigned cmd, long long time, const std::string &data) {
  return "\"cmdId\":" + std::to_string(cmd) + ",\"time\":" + std::to_string(time) + ",\"data\":" + data;
}
}
