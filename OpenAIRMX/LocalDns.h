#pragma once
#include "Broker.h"

namespace air {
inline Bytes dnsReply(const Bytes &query) {
  if (query.size() < 17 || query.size() > 512 || query[2] & 0xf8 ||
      query[4] != 0 || query[5] != 1) return {};
  size_t pos = 12;
  std::string host;
  while (pos < query.size() && query[pos]) {
    unsigned n = query[pos++];
    if (n > 63 || n > query.size() - pos) return {};
    if (!host.empty()) host += '.';
    while (n--) {
      char c = char(query[pos++]);
      host += (c >= 'A' && c <= 'Z') ? char(c + ('a' - 'A')) : c;
    }
    if (host.size() > 253) return {};
  }
  if (query.size() - pos < 5) return {};
  const bool known = host == "i.airmx.cn" || host == "awm.airmx.cn" || host == "mqtt.airmx.cn";
  const bool answer = known && query[pos + 1] == 0 && query[pos + 2] == 1 &&
                      query[pos + 3] == 0 && query[pos + 4] == 1;
  Bytes out(query.begin(), query.begin() + pos + 5);
  out[2] = 0x84 | (query[2] & 1);
  out[3] = known ? 0 : 3;
  out[6] = 0;
  out[7] = answer ? 1 : 0;
  for (size_t i = 8; i < 12; ++i) out[i] = 0;
  if (answer) {
    const Bytes a{0xc0, 0x0c, 0, 1, 0, 1, 0, 0, 0, 30, 0, 4, 192, 168, 4, 1};
    out.insert(out.end(), a.begin(), a.end());
  }
  return out;
}
}
