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
  uint32_t lastPacket=0;
  int owner=-1;
};
constexpr unsigned capacity=6;
Link links[capacity+1];
struct {
  std::map<String,String> values;
  String getString(String key){return values.count(key)?values[key]:String();}
  int putString(String key,String v){values[key]=v;return int(v.size());}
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
  for(unsigned i=0;i<capacity;i++) units[i].load(i);
  assert(units[0].deviceId==13330 && units[0].waterType==2 && units[0].ruleCount==1);
  auto pair=[](unsigned i,bool pro,std::string key){
    http.args={{"path",pro?"eagle/GET/genId":"aw/GET/genId"},
      {"params","{\"type\":20,\"mac\":\"123456789ab"+std::to_string(i)+"\",\"key\":\""+key+"\"}"}};
    registerDevice(pro);
  };
  std::string sent[capacity];
  for(unsigned i=0;i<capacity;i++){
    bool pro=i>=3;
    auto &u=units[i];
    auto &c=links[i];
    std::string key="k"+std::to_string(i);
    if(i){pair(i,pro,key);assert(http.status==200);pair(i,pro,key);assert(http.status==200);}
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
  std::cout<<"PASS 3 A3S + 3 AirPro, legacy NVS, ID collisions, recovery, routing, settings, reconnect\n";
}
