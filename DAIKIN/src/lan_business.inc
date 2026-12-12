// Application-loop owner only. Borrowed datagrams never survive this call.
#include "../../common/lan_wire_v4.h"
#include <mbedtls/sha256.h>
static lan_v4_server lanBusinessServer={};
static bool lanBusinessContext(const ph_auth_context *context){
  return localAuthReady&&!configRecovery&&context&&context->owner==&localAuth&&
    (context->source==PH_AUTH_UDP_PAIR||context->source==PH_AUTH_UDP_MQTT)&&
    ph_auth_context_valid(context,PH_AUTH_SCOPE_CONTROL);
}
static ph_buf *lanBusinessCopy(const String &text){
  if(!text.length()||text.length()>LAN_V4_RESPONSE_MAX)return nullptr;
  ph_buf *copy=ph_buf_new(text.length()+1);if(!copy)return nullptr;
  memcpy(copy->buf,text.c_str(),text.length());copy->len=text.length();copy->buf[copy->len]=0;return copy;
}
static bool lanMemoryReady(){
  return ESP.getFreeHeap()>=24576&&ESP.getMaxAllocHeap()>=12288;
}
#ifdef IOTCLOUD_BRY88_SCREEN
// Only a fresh, authenticated command reaches dispatch. Keep its original
// bytes for digest/replay checks when re-entering the server from the loop.
struct LanStatusWait {
  lan_v4_packet packet;
  String body;
  char ip[16];
  uint16_t port;
  uint32_t started;
};
static LanStatusWait *waitingStatus=nullptr;
struct LanAdmission {
  const lan_v4_packet &packet;
  bool defer;
};
static bool lanStatusRead(const void *data,size_t length){
  ph_value root,action,params;
  return phv_parse(PH_WIRE_MSGPACK,data,length,&root)&&phv_get(&root,"action",&action)&&
    phv_equal_text(&action,"status.get")&&phv_get(&root,"params",&params)&&
    params.kind==PHV_MAP&&phv_keys(&params,"");
}
#endif
static void releaseLanBusiness(){
#ifdef IOTCLOUD_BRY88_SCREEN
  delete waitingStatus;
  waitingStatus=nullptr;
#endif
  lan_v4_server_release(&lanBusinessServer);
}
static ph_buf *lanBusinessDispatch(void *user,const void *data,size_t length,const ph_auth_context *context,bool *admitted){
  *admitted=false;
  if(otaActive||!lanBusinessContext(context))return nullptr;
  // Admission precedes request allocation/service execution. Do not burn ids
  // when no service could run; after execution the id is always committed.
  if(!lanMemoryReady()){
#ifdef IOTCLOUD_BRY88_SCREEN
    if(user&&!waitingStatus&&lanStatusRead(data,length))static_cast<LanAdmission *>(user)->defer=true;
#else
    (void)user;
#endif
    return nullptr;
  }
  ph_value root={},action,id;bool allowed=false;
  if(phv_parse(PH_WIRE_MSGPACK,data,length,&root)&&phv_get(&root,"action",&action))
    allowed=phv_equal_text(&action,"status.get")||phv_equal_text(&action,"capabilities.get")||
      phv_equal_text(&action,"indicator.set")||phv_equal_text(&action,"co2.calibrate")||phv_equal_text(&action,"name.set");
#ifdef IOTCLOUD_BRY88_SCREEN
  if(!allowed) for(const char *name:{"screen.link.get","screen.media.begin","screen.media.chunk","screen.media.commit","screen.media.cancel","screen.media.get","screen.push.send","screen.push.update","screen.push.get","screen.push.dismiss","screen.push.select","screen.stream.get","screen.stream.start","screen.stream.stop"})
    if(phv_equal_text(&action,name)){allowed=true;break;}
#endif
  if(!allowed){
    // CONTROL never inherits ADMIN. Echo a valid request id without borrowing it.
    DynamicJsonDocument reply(512);reply["code"]="unauthorized";
    char requestId[65];if(phv_get(&root,"request_id",&id)&&phv_text(&id,requestId,sizeof(requestId)))reply["request_id"]=String(requestId);
    String wire;serializeWireMP(reply,wire);ph_buf *copy=lanBusinessCopy(wire);
    if(copy)*admitted=true;
    return copy;
  }
  String request(static_cast<const char *>(data),length);
  if(request.length()!=length)return nullptr;
  *admitted=true; // execute may mutate even if its eventual response cannot allocate.
  const String response=execute(request,true);
  return lanBusinessCopy(response);
}
static bool lanBusinessSend(void *user,const char *ip,uint16_t port,const void *bytes,size_t length){
#ifdef IOTCLOUD_BRY88_SCREEN
  // Suppress only this dispatch's busy reply, and only after owning the input.
  auto *admission=static_cast<LanAdmission *>(user);
  if(admission&&admission->defer){
    const auto &packet=admission->packet;
    auto *wait=new(std::nothrow) LanStatusWait;
    if(wait&&strlen(ip)<sizeof(wait->ip)&&wait->body.concat(static_cast<const char *>(packet.body),packet.body_length)){
      wait->packet=packet;
      wait->packet.body=wait->body.c_str();
      strcpy(wait->ip,ip); // IPv4 from sensorUdp.remoteIP().toString()
      wait->port=port;
      wait->started=millis();
      waitingStatus=wait;
      return true;
    }
    delete wait;
  }
#else
  (void)user;
#endif
  IPAddress address;if(!address.fromString(ip)||!port||!sensorUdp.beginPacket(address,port))return false;
  return sensorUdp.write(static_cast<const uint8_t *>(bytes),length)==length&&sensorUdp.endPacket()==1;
}
static lan_v4_ops lanBusinessOps(){
  lan_v4_ops ops={};ops.local=deviceId.c_str();ops.boot=sensorBoot;
  ops.now=[](void *)->uint32_t{return millis();};
  ops.authorize=[](void *,const char *peer,const uint8_t token[16],ph_auth_context *context){
    char text[33];lan_auth_hex(token,text);
    return localAuthReady&&!configRecovery&&ph_auth_udp_check(&localAuth,peer,text,context)&&lanBusinessContext(context);
  };
  ops.valid=[](void *,const ph_auth_context *context){return lanBusinessContext(context);};
  ops.digest=[](void *,const void *data,size_t length,uint8_t output[32]){return mbedtls_sha256_ret(static_cast<const unsigned char *>(data),length,output,0)==0;};
  ops.dispatch=lanBusinessDispatch;ops.send=lanBusinessSend;return ops;
}
static bool lanBusinessPacket(const ph_value *root,const char *ip,uint16_t port){
  ph_value version;int64_t value;
  if(!phv_get(root,"v",&version)||!phv_int(&version,&value)||value!=4)return false;
  // Consume malformed v4 without allowing it to fall through into v3 handlers.
  lan_v4_packet packet;if(!lan_v4_decode_value(root,&packet))return true;
  if(!localAuthReady||configRecovery)return true;
  lan_v4_ops ops=lanBusinessOps();char scratch[LAN_V4_FRAME_MAX];
#ifdef IOTCLOUD_BRY88_SCREEN
  LanAdmission admission{packet,false};
  ops.user=&admission;
#endif
  lan_v4_server_input(&lanBusinessServer,&ops,&packet,ip,port,scratch,sizeof(scratch));return true;
}
static void pollLanBusiness(){
  const lan_v4_ops ops=lanBusinessOps();
  lan_v4_server_expire(&lanBusinessServer,&ops);
  if(otaActive||configRecovery||!localAuthReady){releaseLanBusiness();return;}
#ifdef IOTCLOUD_BRY88_SCREEN
  auto *wait=waitingStatus;
  if(!wait||(!lanMemoryReady()&&uint32_t(millis()-wait->started)<200))return;
  // No admission context on replay: persistent pressure returns busy once.
  char scratch[LAN_V4_FRAME_MAX];
  lan_v4_server_input(&lanBusinessServer,&ops,&wait->packet,wait->ip,wait->port,scratch,sizeof(scratch));
  waitingStatus=nullptr;
  delete wait;
#endif
}

static void advertiseLanBusiness(){
  MDNS.addService("openiot","udp",LAN_V4_PORT);
  MDNS.addServiceTxt("openiot","udp","id",deviceId);
  MDNS.addServiceTxt("openiot","udp","model","daikin");
  MDNS.addServiceTxt("openiot","udp","variant",DAIKIN_VARIANT);
  MDNS.addServiceTxt("openiot","udp","firmware",version);
  MDNS.addServiceTxt("openiot","udp","lan_wire","4");
  MDNS.addServiceTxt("openiot","udp","codec","msgpack");
}
