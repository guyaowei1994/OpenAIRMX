#include <cassert>
#include <iostream>
#include "Broker.h"
#include "Protocol.h"
#include "PowerState.h"
#include "LocalDns.h"

using namespace air;

static bool submit(Session &s, const Bytes &wire, const AcceptTopic &allow, const Receive &receive) {
  Packet packet;
  int status = 0;
  for (uint8_t byte : wire) status = packet.feed(byte);
  return status == 1 && handle(s, packet, allow, receive);
}

static Bytes mqttField(const std::string &str) {
  Bytes result{uint8_t(str.size() >> 8), uint8_t(str.size())};
  result.insert(result.end(), str.begin(), str.end());
  return result;
}

#include "Schedule.h"

int main() {
  // 2026-11-23 07:00 Beijing (Monday), and 2026-11-28 (Saturday).
  const int64_t monday = 1795388400;
  const int64_t saturday = monday + 5 * 86400;
  air::Rule plans[] = {{420, 31, true, true}, {420, 96, false, true}};
  assert(air::validRules(plans, 2));
  assert(air::scheduledRule(plans, 2, monday) == &plans[0]);
  assert(air::scheduledRule(plans, 2, saturday) == &plans[1]);
  assert(air::scheduledRule(plans, 2, monday - 1) == nullptr);
  plans[1].days |= 1;
  assert(!air::validRules(plans, 2));
  plans[1].enabled = false;
  assert(air::validRules(plans, 2));
  assert(air::scheduledRule(plans, 2, saturday) == nullptr);
  plans[0].mode = 1;
  plans[0].value = 55;
  assert(air::validRules(plans, 2));
  plans[0].value = 54;
  assert(!air::validRules(plans, 2));
  plans[0].mode = 0;
  plans[0].value = 60;
  assert(air::validRules(plans, 2));
  plans[1] = {420, 1, true, true, 2, -1};
  assert(!air::validRules(plans, 2));
  air::PowerState timedStart;
  timedStart.send(100, true, 0, 60);
  timedStart.receive(200, true, 1, 60);
  timedStart.receive(300, true, 0, 40);
  assert(timedStart.pending());
  timedStart.receive(400, true, 0, 60);
  assert(timedStart.result == air::PowerResult::Confirmed);
  assert(air::remainingSeconds(400, UINT32_MAX - 599, 5) == 4);
  assert(air::remainingSeconds(5000, 0, 5) == 0);

  std::array<unsigned, 6> mac{};
  assert(macBytes("123456789abc", mac));
  assert(mac[0] + (mac[1] << 8) == 13330);
  assert(macBytes("1", mac) && mac[0] == 0 && mac[5] == 1);
  assert(!macBytes("foo!", mac) && !macBytes("123456789abcd", mac));
  assert(matches("airwater/01/1/0/1/+", "airwater/01/1/0/1/13330"));
  assert(matches("airwater/#", "airwater/01/1/0/1/13330"));
  assert(matches("airwater/#", "airwater"));
  assert(!matches("airwater/#/wrong", "airwater/01"));
  assert(!matches("airwater/+", "airwater"));
  const auto tx = toDevice(13330), rx = fromDevice(13330);
  auto allowed = [&](const std::string &topic, bool sending) { return topic == (sending ? rx : tx); };
  std::vector<Bytes> replies;
  std::string last;
  auto receive = [&](const std::string &topic, const std::string &msg) {
    assert(topic == rx);
    last = msg;
  };
  Session device;
  auto attach = [&] {
    device = {};
    device.send = [&](const Bytes &b) { replies.push_back(b); return true; };
    Bytes connect{0,4,'M','Q','T','T',4,2,0,20,0,3,'a','w','1'};
    assert(submit(device, frame(0x10, connect), allowed, receive));
    assert(device.ready && device.keepalive == 20);
    assert((replies.back() == Bytes{0x20,2,0,0}));
  };
  auto subscribe = [&](const std::string &topic) {
    Bytes sub{0,1};
    auto f = mqttField(topic);
    sub.insert(sub.end(), f.begin(), f.end());
    sub.push_back(1);
    assert(submit(device, frame(0x82, sub), allowed, receive));
  };
  attach();
  subscribe("#");
  assert((replies.back() == Bytes{0x90,3,0,1,0x80}));
  subscribe(tx);
  assert((replies.back() == Bytes{0x90,3,0,1,0}));
  assert(submit(device, {0xc0,0}, allowed, receive));
  assert((replies.back() == Bytes{0xd0,0}));

  const std::string state = "{\"cmdId\":1001,\"data\":{\"power\":0,\"h0\":5042}}";
  auto msg = mqttField(rx);
  msg.insert(msg.end(), {0,7});
  msg.insert(msg.end(), state.begin(), state.end());
  assert(submit(device, frame(0x32, msg), allowed, receive));
  assert(last == state);
  assert((replies.back() == Bytes{0x40,2,0,7}));

  auto body = commandBody(1000, 1700000000, "{\"power\":1,\"mode\":1,\"cadr\":42,\"lock\":0,\"uv\":1,\"anion\":1}");
  assert(publish(device, tx, "{" + body + "}"));
  auto expected = mqttField(tx);
  expected.push_back('{');
  expected.insert(expected.end(), body.begin(), body.end());
  expected.push_back('}');
  assert(replies.back() == frame(0x30, expected));
  assert(!submit(device, {0xe0,0}, allowed, receive));

  attach();
  assert(!publish(device, tx, "{}"));
  subscribe(tx);
  assert(publish(device, tx, "{}"));
  Packet tooLong;
  assert(!tooLong.feed(0x30) && !tooLong.feed(0xff) && tooLong.feed(0x7f) == -1);
  PowerState power;
  assert(!power.fresh(1));
  power.receive(20, false);
  assert(power.fresh(21) && !power.on);
  power.send(25, true);
  power.receive(24 + 8000, true);
  assert(power.result == PowerResult::Confirmed && power.on);
  power.send(9000, false);
  power.receive(16999, true);
  assert(power.pending());
  power.receive(17000, false);
  assert(power.result == PowerResult::Timeout && !power.on);
  assert(!power.fresh(47000));
  power.send(18000, true);
  power.disconnect();
  assert(!power.fresh(18001) && power.result == PowerResult::Timeout);
  Bytes query{0x12,0x34,1,0,0,1,0,0,0,0,0,0,3,'a','w','m',5,'a','i','r','m','x',2,'c','n',0,0,1,0,1};
  auto reply = dnsReply(query);
  assert(reply.size() == query.size() + 16 && reply[7] == 1);
  assert((Bytes(reply.end()-4, reply.end()) == Bytes{192,168,4,1}));
  query[14] = 'q';
  reply = dnsReply(query);
  assert(reply.size() == query.size() && reply[3] == 3 && reply[7] == 0);
  query.resize(18);
  assert(dnsReply(query).empty());
  assert(commandTopic(true,42) == "airmx/01/1/1/0/1/42");
  assert(reportTopic(true,42,"airmx/01/0/1/1/1/42"));
  assert(!reportTopic(true,42,"airmx/01/0/1/1/1/142"));
  assert(!reportTopic(false,42,"airmx/01/0/1/1/1/42"));
  int values[] = {1,3,100,0,1};
  assert(airProBody(100,1700000000,proControl(values)) ==
    R"("cmdId":100,"name":"control","time":1700000000,"from":4,"data":{"power":1,"heatStatus":0,"mode":3,"cadr":100,"denoise":1})");
  assert(airProBody(40,1700000000,"{}") ==
    R"("cmdId":40,"name":"instantPush","time":1700000000,"from":4,"data":{})");
  Bytes mq{0,1,1,0,0,1,0,0,0,0,0,0,4,'m','q','t','t',5,'a','i','r','m','x',2,'c','n',0,0,1,0,1};
  assert(dnsReply(mq).size()==mq.size()+16);
  std::cout << body << '\n';
}
