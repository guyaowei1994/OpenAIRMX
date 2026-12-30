// Host integration test. Exercise the firmware's actual registry, broker routing,
// control/state and timers with in-memory sockets, preferences and HTTP.
#include <algorithm>
#include <cassert>
#include <cstring>
#include <ctime>
#include <iostream>
#include <map>
#include <cJSON.h>
#include "Protocol.h"
#include "Broker.h"
#include "PowerState.h"
#include "Schedule.h"

struct String : std::string {
  using std::string::string;
  String(std::string s):std::string(s){}
  String(const char *s):std::string(s){}
  String(double x,int):std::string(std::to_string(x)){}
  template<class T, typename = std::enable_if_t<std::is_integral_v<T>>>
  String(T x):std::string(std::to_string(x)){}
  String substring(size_t i,size_t j=std::string::npos)const{return substr(i,j-i);}
  int indexOf(char c,int i)const{return int(find(c,i));}
  int toInt()const{return std::stoi(*this);}
  bool startsWith(const char *p)const{return find(p)==0;}
  void trim(){}
  void remove(size_t i){erase(i);}
  void replace(const char *a,const char *){erase(std::remove(begin(),end(),*a),end());}
  template<class T> String operator+(T x) const {String s=*this;s+=String(x);return s;}
  String operator+(char x) const {String s=*this;s+=x;return s;}
};
struct Socket {
  bool live=false;
  int peer=1;
  int remoteIP(){return peer;}
  bool connected(){return live;}
  operator bool(){return live;}
  void stop(){live=false;}
  int read(){return -1;}
  int available(){return 0;}
  size_t write(const uint8_t*,size_t n){return n;}
};
using WiFiClient=Socket;
struct {Socket accept(){return {};}} listener;
struct Link {
  Socket socket;
  air::Session session;
  air::Packet packet;
  uint32_t lastPacket=0, channelAt=0;
  int owner=-1;
};
constexpr unsigned capacity=6;
Link links[capacity+1];
struct {
  std::map<String,String> values;
  String getString(String key){return values.count(key)?values[key]:String();}
  bool writable=true;
  int putString(String key,String v){if(!writable)return 0;values[key]=v;return int(v.size());}
  bool isKey(String k){return values.count(k);}
  int getUChar(String k,int fallback){return isKey(k)?values[k].toInt():fallback;}
  int putUChar(String k,int v){values[k]=String(v);return 1;}
} prefs;
constexpr int HTTP_GET=0, HTTP_POST=1;
struct {
  std::map<String,String> args;
  int status=0;
  String response;
  int method(){return HTTP_POST;}
  bool hasArg(String k){return args.count(k);}
  String arg(String k){return hasArg(k)?args[k]:String();}
  void send(int code,String="",String data=""){status=code;response=data;}
} http;
struct {void println(const char *){}} Serial;
struct IPAddress {String toString(){return "";}bool operator!=(IPAddress){return false;}};
IPAddress homeAddress(){return {};}
String homeStatus(){return "connected";}
bool clockReady(){return true;}
bool fromDeviceNetwork(){return true;}
bool allowWebRequest(bool=false){return true;}
uint32_t millis(){return 12345;}
constexpr bool realProfile=true, storageReady=true;
constexpr char firmwareVersion[]="test";
String inventory();
String quoted(const String &s){return String("\"")+s+"\"";}
cJSON *parse(const char *s){return cJSON_Parse(s);}
int number(const cJSON *o,const char *k,int low,int high,int fallback=-1){
  auto v=cJSON_GetObjectItemCaseSensitive(o,k);
  return cJSON_IsNumber(v)&&v->valuedouble==v->valueint&&v->valueint>=low&&v->valueint<=high?v->valueint:fallback;
}
std::string fieldsJson(const char *const *,const int *v,size_t){return std::to_string(v[0])+":"+std::to_string(v[1]);}
// A distinct synthetic signature per fixture checks that the right key was selected.
std::string signature(const std::string &,const String &s){return s;}
#include "Appliance.h"
#include "Fleet.h"

int main(){
  prefs.values["device"]="123456789abck0";
  prefs.values["waterType"]="2";
  prefs.values["weekly"]=R"([{"minute":100,"days":3,"on":false,"enabled":true}])";
  prefs.values["label"]="卧室";
  for(unsigned i=0;i<capacity;i++) units[i].load(i);
  loadLayout();
  assert(units[0].name=="卧室");
  http.args={{"plain",R"([{"unit":1,"name":"床边"}])"}};
  saveLayout();assert(http.status==200);
  assert(units[0].deviceId==13330 && units[0].waterType==2 && units[0].ruleCount==1);
  auto pair=[](unsigned i,bool pro,std::string key,const char *type="20"){
    http.args={{"path",pro?"eagle/GET/genId":"aw/GET/genId"},
      {"params",std::string("{\"type\":")+type+",\"mac\":\"123456789ab"+std::to_string(i)+"\",\"key\":\""+key+"\"}"}};
    registerDevice(pro);
  };
  // Unknown humidifier types (A3S_V2 reports 21) must not take a slot.
  pair(1,false,"unsupported","22");
  assert(http.status==400 && !units[1].registered);
  std::string sent[capacity];
  for(unsigned i=0;i<capacity;i++){
    bool pro=i>=3;
    auto &u=units[i];
    auto &c=links[i];
    std::string key="k"+std::to_string(i);
    // Unit 2 is an A3S V2, which registers as type 21 and expects electrolysis defaults.
    const bool v2=!pro && i==1;
    if(i){
      pair(i,pro,key,v2?"21":"20");assert(http.status==200);
      pair(i,pro,key,v2?"21":"20");assert(http.status==200);
      if(v2){
        assert(http.response.find("\"awId\":13331")!=std::string::npos);
        assert(http.response.find("\"electrolysisLevel1OpenTime\":60")!=std::string::npos);
        assert(http.response.find("\"electrolysisLevel4OffTime\":1800")!=std::string::npos);
      }else{
        assert(http.response.find("electrolysis")==std::string::npos);
      }
    }
    assert(u.registered && u.deviceId==13330+i && u.pro==pro);
    assert(u.signingKey==key);
    std::string tx=air::commandTopic(pro,u.deviceId);
    assert(route(c,tx,false));
    c.socket.live=true;
    c.session.ready=true;
    c.session.subscribed=tx;
    c.session.send=[&,i](const air::Bytes &b){sent[i].assign(b.begin(),b.end());return true;};
    auto rx=pro?"airmx/01/0/1/1/1/"+std::to_string(u.deviceId):air::fromDevice(u.deviceId);
    assert(route(c,rx,true));
    assert(!route(c,air::fromDevice(13330+(i+1)%capacity),true));
    assert(!route(c,air::commandTopic(!pro,u.deviceId),false));
    if(pro){
      std::string report=R"({"cmdId": 210,"data":{"power":0,"heatStatus":0,"mode":1,"cadr":42,"denoise":1,"t0":23,"prm":720,"g4Percent":68},"sig":")";
      u.report(rx,report+"other\"}");
      assert(!u.fresh());
      u.report(rx,report+key+"\"}");
      assert(u.rpm==720 && u.temperature==23 && u.filters[0]==68);
      u.report(rx,R"({"cmdId":200,"data":{"co2":560,"pm25":9},"sig":")"+key+"\"}");
      assert(u.co2==560 && u.pm25==9);
    } else {
      u.report(rx,R"({"cmdId":1001,"data":{"power":0,"water":110,"cadr":20,"lock":0,"uv":1,"anion":0,"mode":)"+std::to_string(i?1:5)+"}}");
    }
    assert(u.fresh() && u.commandReady());
    u.stateResponse();
    cJSON *json=parse(http.response.c_str());
    assert(json && !cJSON_HasObjectItem(json,"key"));
    cJSON_Delete(json);
  }
  loadLayout();
  assert(units[0].name=="床边" && displayOrder[5]==5);
  const String draft=R"([{"unit":4,"name":"书房新风"},{"unit":2,"name":"客厅"},{"unit":1,"name":""},{"unit":3,"name":"楼上"},{"unit":5,"name":"卧室"},{"unit":6,"name":"走廊"}])";
  http.args={{"plain",draft}};
  prefs.writable=false;
  saveLayout();assert(http.status==500 && units[0].name=="床边" && displayOrder[0]==0);
  prefs.writable=true;
  saveLayout();assert(http.status==200 && units[0].name.empty() && units[3].name=="书房新风");
  for(auto &u:units) u.name="";
  loadLayout();
  assert(inventory().startsWith("[{\"unit\":4,\"model\":\"AirPro\",\"name\":\"书房新风\""));
  assert(displayOrder[1]==1 && displayOrder[2]==0 && units[1].name=="客厅");
  for(const char *bad: {"[]","{}",R"([{"unit":1,"name":"a"}])",R"([{"unit":1,"name":"a"},{"unit":1,"name":"b"}])",R"([{"unit":7,"name":"c"}])",R"([{"unit":0,"name":"d"}])"}) {
    http.args={{"plain",bad}};saveLayout();assert(http.status==400);
  }
  String dup=draft;
  dup[dup.find("6,")]='2';
  http.args={{"plain",dup}};saveLayout();assert(http.status==400);
  assert(prefs.values["layout"]==draft && units[3].name=="书房新风");
  http.args={{"unit","6"},{"plain","窗边"}};
  dispatch(&Appliance::renameUnit);assert(http.status==200);
  loadLayout();assert(units[5].name=="窗边" && displayOrder[0]==3 && units[1].name=="客厅");
  pair(1,false,"different");assert(http.status==409);
  pair(7,true,"extra");assert(http.status==507);
  http.args={{"plain","1"}};
  dispatch(&Appliance::changePower);assert(http.status==409);
  http.args["unit"]="1x";dispatch(&Appliance::changePower);assert(http.status==404);
  assert(!units[0].canControl() && units[0].applyPower(true)==0);
  units[0].water=0;
  assert(!units[0].canRecover() && !units[0].applyPower(true,-1,-1,true));
  units[0].water=110;
  http.args["unit"]="1";dispatch(&Appliance::changePower);
  assert(http.status==202 && sent[0].find("1:1")!=std::string::npos);
  http.args["unit"]="4";http.args["plain"]=R"({"kind":"mode","value":3})";
  dispatch(&Appliance::changeAdjustment);
  assert(http.status==202 && sent[3].find("\"mode\":3,\"cadr\":100")!=std::string::npos);
  assert(sent[3].find("\"sig\":\"k3\"")!=std::string::npos);
  for(unsigned i:{1,2,4,5}) assert(sent[i].empty() && !units[i].busyCommand());
  http.args={{"unit","5"},{"plain",R"([{"minute":50,"days":3,"on":true,"enabled":true,"mode":3}])"}};
  dispatch(&Appliance::weeklySave);assert(http.status==200);
  http.args["unit"]="2";dispatch(&Appliance::weeklySave);assert(http.status==400);
  Appliance rebooted;
  rebooted.load(4);
  assert(rebooted.pro && rebooted.ruleCount==1 && rebooted.rules[0].mode==3);
  assert(units[0].rules[0].minute==100 && !units[1].ruleCount);
  drop(links[3]);assert(!units[3].fresh() && units[4].fresh());
  assert(route(links[6],"#",false) && links[6].owner<0);
  assert(route(links[6],"airmx/01/0/1/1/1/13333",true) && links[6].owner==3);
  // A second TCP connection arrives while the previous socket still looks live.
  // The broker must not leave a client receiving PINGRESP but no commands.
  drop(links[6]);
  auto &prev=links[1], &next=links[6];
  const auto tx=air::commandTopic(false,units[1].deviceId);
  prev.session.id="a3s-one";
  next.socket.live=true;
  next.session.ready=true;
  next.session.id=prev.session.id;
  air::Bytes ack;
  next.session.send=[&](const air::Bytes &b){ack=b;return true;};
  air::Packet sub;
  sub.header=0x82;
  sub.body={0,7,0,uint8_t(tx.size())};
  sub.body.insert(sub.body.end(),tx.begin(),tx.end());
  sub.body.push_back(0);
  auto subscribe=[&](){
    return air::handle(next.session,sub,[&](const std::string &t,bool publish){
      return route(next,t,publish);
    },[](const std::string &,const std::string &){});
  };
  assert(subscribe());
  if (ack.back()==0x80) {
    drop(prev);
    air::Packet ping;ping.header=0xc0;
    assert(air::handle(next.session,ping,{},{}));
    assert(ack[0]==0xd0);
    std::cerr<<"REPRO: SUBACK rejected, PING still acknowledged, ready="<<next.session.ready
             <<", commandLink="<<units[1].commandLink()<<", fresh="<<units[1].fresh()<<"\n";
    return 2;
  }
  assert(ack==air::Bytes({0x90,3,0,7,0}));
  assert(!prev.socket.live && !prev.session.ready && next.owner==1);
  assert(units[1].commandLink() && !units[1].fresh() && units[2].fresh());
  assert(subscribe() && next.owner==1);
  assert(!route(next,air::fromDevice(units[2].deviceId),true));
  units[1].report(air::fromDevice(units[1].deviceId),R"({"cmdId":1001,"data":{"power":1,"water":100,"cadr":20,"lock":0,"uv":1,"anion":0,"mode":1}})");
  assert(units[1].fresh() && units[1].canControl());
  assert(replacedSessions==1 && !missingChannel(next,80000));
  Link other;
  other.socket.live=true;
  other.session.id="different";
  other.session.ready=true;
  assert(!route(other,tx,false));
  other.session.id=next.session.id;
  other.socket.peer=2;
  assert(!route(other,tx,false));
  assert(conflictingSessions==2 && units[1].link==&next && units[1].fresh());
  // A live but unsubscribed connection expires even when it sends heartbeats.
  other.channelAt=UINT32_MAX-5000;
  other.lastPacket=14998;
  assert(!missingChannel(other,14998));
  assert(missingChannel(other,14999));
  next.session.subscribed.clear();
  assert(!missingChannel(next,99999));
  assert(missingChannel(next,100000));
  assert(subscribe() && !missingChannel(next,100001));
  assert(units[1].fresh() && units[1].commandLink());
  drop(next);
  drop(links[0]);
  // Leave one refused session in the spare slot and exercise brokerTick itself.
  next.session.ready=true;
  next.session.send=[](const air::Bytes &){return true;};
  next.socket.live=true;
  next.channelAt=millis()-20001u;
  next.lastPacket=millis();
  brokerTick();
  assert(!next.session.ready && !next.socket.live && noChannelTimeouts==1);
  assert(units[2].commandLink() && units[2].fresh());
  std::cout<<"PASS overlap takeover, conflict isolation, no-channel timeout, wraparound,  3 A3S + 3 AirPro, legacy NVS, layout persistence and atomicity, ID collisions, recovery, routing, settings, reconnect\n";
}
