#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace air {
using Bytes = std::vector<uint8_t>;
using Send = std::function<bool(const Bytes&)>;

struct Packet {
  uint8_t header = 0;
  unsigned multiplier = 1, remaining = 0;
  bool lengthDone = false;
  Bytes body;

  // Returns -1 for invalid input, 0 for partial packets, 1 for complete.
  int feed(uint8_t byte) {
    if (!header) {
      if (!byte) return -1;
      header = byte;
      return 0;
    }
    if (!lengthDone) {
      remaining += (byte & 127u) * multiplier;
      if (remaining > 2048 || multiplier > 128) return -1;
      if (byte & 128) {
        multiplier *= 128;
        return 0;
      }
      lengthDone = true;
      return remaining ? 0 : 1;
    }
    body.push_back(byte);
    return body.size() == remaining ? 1 : 0;
  }
};

struct Reader {
  const Bytes &bytes;
  size_t pos = 0;
  bool take(uint8_t &out) {
    if (pos >= bytes.size()) return false;
    out = bytes[pos++];
    return true;
  }
  bool number(unsigned &out) {
    uint8_t hi, lo;
    if (!take(hi) || !take(lo)) return false;
    out = (unsigned(hi) << 8) | lo;
    return true;
  }
  bool field(std::string &out) {
    unsigned n;
    if (!number(n) || n > bytes.size() - pos) return false;
    out.assign(bytes.begin() + pos, bytes.begin() + pos + n);
    pos += n;
    return true;
  }
  bool end() const { return pos == bytes.size(); }
};

inline Bytes frame(uint8_t header, const Bytes &body) {
  Bytes out{header};
  size_t n = body.size();
  do {
    uint8_t byte = n % 128;
    n /= 128;
    out.push_back(byte | (n ? 128 : 0));
  } while (n);
  out.insert(out.end(), body.begin(), body.end());
  return out;
}

struct Session {
  bool ready = false;
  unsigned keepalive = 20;
  std::string id, subscribed;
  Send send;
};

inline bool matches(const std::string &filter, const std::string &topic) {
  if (filter.empty()) return false;
  size_t start = 0, current = 0;
  for (;;) {
    const size_t end = filter.find('/', start);
    const size_t next = topic.find('/', current);
    const auto level = filter.substr(start, end == std::string::npos ? end : end - start);
    if (level == "#") return end == std::string::npos;
    if (current > topic.size() || (level != "+" &&
        level != topic.substr(current, next == std::string::npos ? next : next - current))) return false;
    if (end == std::string::npos) return next == std::string::npos;
    start = end + 1;
    current = next == std::string::npos ? topic.size() + 1 : next + 1;
  }
}

inline bool publish(Session &session, const std::string &topic, const std::string &payload) {
  if (!session.ready || !matches(session.subscribed, topic)) return false;
  Bytes body{uint8_t(topic.size() >> 8), uint8_t(topic.size())};
  body.insert(body.end(), topic.begin(), topic.end());
  body.insert(body.end(), payload.begin(), payload.end());
  return session.send(frame(0x30, body));
}

using AcceptTopic = std::function<bool(const std::string&, bool)>;
using Receive = std::function<void(const std::string&, const std::string&)>;

inline bool handle(Session &s, const Packet &p, const AcceptTopic &allowed, const Receive &receive) {
  Reader r{p.body};
  if (!s.ready) {
    std::string protocol, ignored;
    uint8_t level, flags;
    if (p.header != 0x10 || !r.field(protocol) || !r.take(level) || !r.take(flags) ||
        !r.number(s.keepalive) || !r.field(s.id) || s.id.size() > 128)
      return false;
    if (!((protocol == "MQTT" && level == 4) || (protocol == "MQIsdp" && level == 3))) {
      s.send({0x20, 2, 0, 1});
      return false;
    }
    if ((flags & 1) || ((flags & 0x40) && !(flags & 0x80))) return false;
    if (flags & 4) {
      // Parse a Last Will on connect. This stateless prototype does not deliver it.
      if (((flags >> 3) & 3) == 3 || !r.field(ignored) || !r.field(ignored)) return false;
    } else if (flags & 0x38) {
      return false;
    }
    if ((flags & 0x80) && !r.field(ignored)) return false;
    if ((flags & 0x40) && !r.field(ignored)) return false;
    if (!r.end()) return false;
    s.ready = s.send({0x20, 2, 0, 0});
    return s.ready;
  }

  if (p.header == 0xc0) return r.end() && s.send({0xd0, 0});
  if (p.header == 0xe0) return false;
  unsigned id;
  if (p.header == 0x82 || p.header == 0xa2) {
    if (!r.number(id) || !id) return false;
    Bytes reply{uint8_t(id >> 8), uint8_t(id)};
    bool subscribe = p.header == 0x82;
    if (r.end()) return false;
    while (!r.end()) {
      std::string topic;
      if (!r.field(topic) || topic.empty()) return false;
      if (subscribe) {
        uint8_t qos;
        if (!r.take(qos) || qos > 2) return false;
        bool accept = allowed(topic, false);
        if (accept) s.subscribed = topic;
        reply.push_back(accept ? 0 : 0x80);
      } else if (s.subscribed == topic) {
        s.subscribed.clear();
      }
    }
    return s.send(frame(subscribe ? 0x90 : 0xb0, reply));
  }
  if ((p.header >> 4) != 3) return false;
  unsigned qos = (p.header >> 1) & 3;
  std::string topic;
  if (qos > 1 || !r.field(topic) || !allowed(topic, true) ||
      (qos == 1 && (!r.number(id) || !id))) return false;
  receive(topic, std::string(p.body.begin() + r.pos, p.body.end()));
  return qos == 0 || s.send({0x40, 2, uint8_t(id >> 8), uint8_t(id)});
}
}
