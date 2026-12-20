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

inline std::string airProBody(unsigned cmd, long long stamp, const std::string &data) {
  return "\"cmdId\":" + std::to_string(cmd) + ",\"name\":\"" +
      (cmd == 40 ? "instantPush" : "control") + "\",\"time\":" + std::to_string(stamp) +
      ",\"from\":4,\"data\":" + data;
}

inline std::string commandTopic(bool pro, unsigned id) {
  return pro ? "airmx/01/1/1/0/1/" + std::to_string(id) : toDevice(id);
}

inline bool reportTopic(bool pro, unsigned id, const std::string &topic) {
  if (!pro) return topic == fromDevice(id);
  const std::string suffix = "/1/1/" + std::to_string(id);
  return topic.size() == 12 + suffix.size() && topic.compare(0,9,"airmx/01/") == 0 &&
         (topic[9]=='0' || topic[9]=='1') && topic[10]=='/' &&
         (topic[11]=='0' || topic[11]=='1') && topic.compare(12,suffix.size(),suffix)==0;
}

inline std::string proControl(const int *v) {
  return "{\"power\":" + std::to_string(v[0]) + ",\"heatStatus\":" + std::to_string(v[3]) +
         ",\"mode\":" + std::to_string(v[1]) + ",\"cadr\":" + std::to_string(v[2]) +
         ",\"denoise\":" + std::to_string(v[4]) + "}";
}

template<class Used>
unsigned allocateId(const std::array<unsigned, 6> &mac, Used used) {
  unsigned id = mac[0] + (mac[1] << 8);
  while (!id || used(id)) id = (id + 1) & 65535;
  return id;
}
}
