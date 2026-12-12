#include "product_name.h"
static bool publish(const String &topic,const String &text,bool retain=true){
  if(!topic||!topic.length()||!text)return false;
#ifdef IOTCLOUD_HUB
  if(hubRestartPending())return false;
#endif
#ifdef IOTCLOUD_BRY88_SCREEN
  // Let the MQTT task write multi-packet states and replies. A stalled TCP
  // send must not hold up the G3 screen, UDP polling or snapshot refresh.
  if(text.length()>1024){
    if(!mqtt||!mqttConnected||esp_mqtt_client_get_outbox_size(mqtt)>4096)return false;
    return esp_mqtt_client_enqueue(mqtt,topic.c_str(),text.c_str(),text.length(),1,retain,false)>=0;
  }
#endif
  bool sent=mqtt&&mqttConnected&&esp_mqtt_client_publish(mqtt,topic.c_str(),text.c_str(),text.length(),1,retain)>=0;
#ifdef IOTCLOUD_HUB
  hubLocalPublish(topic,text,retain);
#endif
  return sent;
}
static bool mqttStateJson(String &text,void (*fill)(JsonObject),size_t capacity=4096,bool binary=false){
  text="";
  for(;;){
    DynamicJsonDocument doc(capacity);
    if(doc.capacity()<capacity)return false;
    fill(doc.to<JsonObject>());
    if(doc.overflowed()){
      if(capacity>=8192)return false;
      capacity*=2;continue;
    }
    const size_t length=binary?measureMsgPack(doc):measureJson(doc);
    if(!text.reserve(length))return false;
    const size_t written=binary?serializeWireMP(doc,text):serializeJson(doc,text);
    return text&&written==length&&text.length()==length;
  }
}
static void httpStatusBody(JsonObject out){
  out["code"]="ok";state(out.createNestedObject("data"));
}
static void haStateBody(JsonObject out){
  JsonObject sensors=out.createNestedObject("sensors");uint32_t now=millis();
  for(unsigned i=0;i<SENSOR_COUNT;i++)if(sensorPresent(i)){JsonObject value=sensors.createNestedObject(keys[i]);bool valid=readings[i].valid(now);value["valid"]=valid;if(valid)value["value"]=readings[i].value;else value["value"]=nullptr;}
}
static uint32_t publishedDescriptor=0;
static void publishState(){
  // Reuse the owned business snapshot; only HA and sensor feeds build here.
  if(businessStatusInvalid)pollBusinessStatusCache(millis());
  if(businessStatusReady)publish(mqttRoot+"/state",cachedBusinessState());
  {String text;if(mqttStateJson(text,haStateBody,2048))publish(mqttRoot+"/ha/state",text);}
  // Metadata is retained. Keep periodic samples independent of its revision.
  const uint32_t revision=sensorDescriptorRevision();
  if(revision!=publishedDescriptor){
    String text;
    if(mqttStateJson(text,sensorMetadata,2048,true)&&publish(sensorRoot+"/metadata",text))publishedDescriptor=revision;
  }
  {String text;if(mqttStateJson(text,sensorBody,2048,true))publish(sensorRoot+"/state",text,false);}
}

static String mqttAccountScope(const char *user){
  if(!*user)return "local";
  String encoded="u_";
  encoded.reserve(2+strlen(user)*2);
  static const char hex[]="0123456789abcdef";
  for(;*user;user++){
    const uint8_t c=(uint8_t)*user;
    encoded+=hex[c>>4];encoded+=hex[c&15];
  }
  return encoded;
}
static void discovery(){
  String encoded=mqttAccountScope(config["mqtt"]["user"]|"");
  String haRoot="homeassistant/sensor/"+encoded+"/daikin_"+deviceId+"_";
  const char *classes[]={"pm25","carbon_dioxide","temperature","humidity","volatile_organic_compounds_parts","","pm10"};
  for(unsigned i=0;i<SENSOR_COUNT;i++){
    if(!sensorPresent(i)){publish(haRoot+keys[i]+"/config","");continue;}
    DynamicJsonDocument doc(1536);doc["name"]=ph_i18n(String(config["device"]["language"]|"zh-CN")=="en"?PH_LANG_EN:PH_LANG_ZH,(const char *const[]){"PM2.5","二氧化碳","温度","湿度","总挥发性有机物","甲醛","PM10"}[i],(const char *const[]){"PM2.5","Carbon dioxide","Temperature","Humidity","TVOC","Formaldehyde","PM10"}[i]);doc["unique_id"]=encoded+"_daikin_"+deviceId+"_"+keys[i];
    doc["state_topic"]=mqttRoot+"/ha/state";doc["availability_topic"]=mqttRoot+"/availability";
    doc["value_template"]=String("{{ value_json.sensors.")+keys[i]+".value if value_json.sensors."+keys[i]+".valid else 'None' }}";
    doc["unit_of_measurement"]=units[i];if(*classes[i])doc["device_class"]=classes[i];doc["state_class"]="measurement";doc["expire_after"]=30;
    JsonObject dev=doc.createNestedObject("device");dev["identifiers"]=encoded+"_daikin_"+deviceId;dev["name"]=daikin::productName(config["device"]["name"].as<const char *>());dev["model"]=hardwareModel;dev["manufacturer"]="Daikin";dev["sw_version"]=version;
    String text;serializeJson(doc,text);publish(haRoot+keys[i]+"/config",text);
  }
}
static bool mqttSensorCommand=false;
static volatile bool mqttOnline=false,haBirth=false;
#ifndef IOTCLOUD_HUB
static void releaseMqttBuffer(){
  free(mqttPending);mqttPending=nullptr;
}
#endif
static void mqttEvent(void *,esp_event_base_t,int32_t eventId,void *eventData){
#ifdef IOTCLOUD_HUB
  if(hubRestartPending())return;
#endif
  auto event=(esp_mqtt_event_handle_t)eventData;
  mqttLastEvent=eventId;
  if(eventId==MQTT_EVENT_ERROR&&event->error_handle){mqttErrorType=event->error_handle->error_type;mqttSocketError=event->error_handle->esp_transport_sock_errno;}
  if(eventId==MQTT_EVENT_CONNECTED){mqttConnected=true;mqttCommandReady=false;commandSubId=esp_mqtt_client_subscribe(mqtt,(mqttRoot+"/command").c_str(),1);esp_mqtt_client_subscribe(mqtt,"homeassistant/status",1);esp_mqtt_client_subscribe(mqtt,(sensorRoot+"/command").c_str(),1);}
  if(eventId==MQTT_EVENT_SUBSCRIBED&&event->msg_id==commandSubId){mqttCommandReady=true;mqttOnline=true;}
  if(eventId==MQTT_EVENT_DISCONNECTED){
    mqttConnected=false;mqttCommandReady=false;
#ifndef IOTCLOUD_HUB
    if(mqttReceiving){releaseMqttBuffer();mqttReceiving=false;}
#endif
  }
  #ifdef IOTCLOUD_HUB
  if(eventId==MQTT_EVENT_CONNECTED)hubSubscribe();
  if(eventId==MQTT_EVENT_DATA&&hubCapture(event,0))return;
#endif
  if(eventId!=MQTT_EVENT_DATA||event->retain)return; // Never execute retained commands.
  if(event->current_data_offset==0){
    if(mqttQueued)return;
#ifndef IOTCLOUD_HUB
    // A new first fragment supersedes any interrupted receive.
    releaseMqttBuffer();mqttReceiving=false;
#endif
    const char *topic=event->topic;
    size_t length=event->topic_len;
    if(length==sizeof("homeassistant/status")-1 && !memcmp(topic,"homeassistant/status",length)){
      if(event->data_len==6 && !memcmp(event->data,"online",6))haBirth=true;
      return;
    }
    auto commandTopic=[&](const String &root){
      return length==root.length()+sizeof("/command")-1 &&
             !memcmp(topic,root.c_str(),root.length()) && !memcmp(topic+root.length(),"/command",sizeof("/command")-1);
    };
    mqttSensorCommand=commandTopic(sensorRoot);
    mqttReceiving=(mqttSensorCommand||commandTopic(mqttRoot))&&event->total_data_len>0&&event->total_data_len<=4096;
    mqttReceived=0;
#ifndef IOTCLOUD_HUB
    if(!mqttReceiving)return;
    mqttExpected=event->total_data_len;
    mqttPending=static_cast<char*>(malloc(mqttExpected+1));
    mqttReceiving=mqttPending!=nullptr;
#endif
  }
  // A continuation of a dropped message must not release a queued command.
  if(!mqttReceiving)return;
  if(event->current_data_offset!=(int)mqttReceived||event->data_len<=0||
#ifndef IOTCLOUD_HUB
     event->total_data_len!=int(mqttExpected)||
#endif
     event->data_len>event->total_data_len-event->current_data_offset||mqttReceived+size_t(event->data_len)>4096){
#ifndef IOTCLOUD_HUB
    releaseMqttBuffer();
#endif
    mqttReceiving=false;return;
  }
  memcpy(mqttPending+mqttReceived,event->data,event->data_len);mqttReceived+=event->data_len;
  if(mqttReceived==(size_t)event->total_data_len){mqttPending[mqttReceived]=0;portENTER_CRITICAL(&mqttMux);mqttQueued=true;portEXIT_CRITICAL(&mqttMux);mqttReceiving=false;}
}
static void stopMqtt(){
  if(mqtt){esp_mqtt_client_stop(mqtt);esp_mqtt_client_destroy(mqtt);mqtt=nullptr;}
  mqttConnected=false;mqttCommandReady=false;mqttOnline=false;for(auto &s:sessions)s=SensorSession();
  mqttReceiving=false;mqttReceived=0;mqttSensorCommand=false;
  portENTER_CRITICAL(&mqttMux);mqttQueued=false;portEXIT_CRITICAL(&mqttMux);
#ifndef IOTCLOUD_HUB
  releaseMqttBuffer();
#else
  mqttPending[0]=0;
#endif
}
static void startMqtt(){
#ifdef IOTCLOUD_HUB
  if(hubRestartPending())return;
#endif
  stopMqtt();
#ifdef IOTCLOUD_HUB
  hubConfigureUpstream();mqttOnline=hubReady();
#endif
  const char *host=config["mqtt"]["host"]|"";
  String userKey=mqttAccountScope(config["mqtt"]["user"]|"");
  mqttRoot="phicomm/v2/"+userKey+"/daikin/"+deviceId;
  sensorRoot="phicomm/v2/"+userKey+"/sensor/"+deviceId;
  if(!*host||!connectionEnabled(PH_CONN_MQTT))return;
  // Both adapters assemble fragmented input and the SDK streams large output.
  // A hub must leave byte heap available for its HAP graph and UDP receipts.
  constexpr int bufferSize=1024;
  esp_mqtt_client_config_t c={};
  String clientId="daikin-"+deviceId,availability=mqttRoot+"/availability";
#if ESP_IDF_VERSION_MAJOR >= 5
  c.broker.address.hostname=host;c.broker.address.port=config["mqtt"]["port"]|1883;c.broker.address.transport=MQTT_TRANSPORT_OVER_TCP;
  c.credentials.username=config["mqtt"]["user"]|"";c.credentials.authentication.password=config["mqtt"]["password"]|"";c.credentials.client_id=clientId.c_str();
  c.session.last_will.topic=availability.c_str();c.session.last_will.msg="offline";c.session.last_will.qos=1;c.session.last_will.retain=1;
  c.buffer.size=bufferSize;c.buffer.out_size=bufferSize;c.session.keepalive=30;
#else
  c.host=host;c.port=config["mqtt"]["port"]|1883;c.username=config["mqtt"]["user"]|"";c.password=config["mqtt"]["password"]|"";
  c.client_id=clientId.c_str();c.lwt_topic=availability.c_str();c.lwt_msg="offline";c.lwt_qos=1;c.lwt_retain=1;c.buffer_size=bufferSize;c.out_buffer_size=bufferSize;c.keepalive=30;
#endif
  mqtt=esp_mqtt_client_init(&c);
  if(!mqtt || esp_mqtt_client_register_event(mqtt,MQTT_EVENT_ANY,mqttEvent,nullptr)!=ESP_OK ||
     esp_mqtt_client_start(mqtt)!=ESP_OK)stopMqtt();
}
