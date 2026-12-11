/* SPDX-License-Identifier: GPL-3.0-or-later */
// All inventory, UDP transaction and business routing state belongs to loop().
// mDNS only supplies explicit capability/routing hints, never credentials.
static iotcloud::HubLanDiscovery hubLanDiscovery;
static bool hubLanRouteConfirmed(const iotcloud::HubLanDiscovery::Peer &);
static const char *hubLanWaitReason="idle";
static mdns_search_once_t *hubLanSearch=nullptr;
static uint32_t hubLanNextDiscovery=0;
static bool hubLanRegistered(const iotcloud::HubLanDiscovery::Peer &peer){
  for(JsonObjectConst d:config["hub"]["devices"].as<JsonArrayConst>())
    if(d["mac"]==peer.id && d["model"]==peer.model && d["status"]=="active")return true;
  return false;
}
static bool hubLanPaired(const std::string &id){
  char key[33]={};unsigned scopes=0;
  const bool found=localAuthReady&&ph_auth_remote_get(&localAuth,id.c_str(),key,&scopes);
  memset(key,0,sizeof(key));return found&&(scopes&PH_AUTH_SCOPE_CONTROL);
}
static void hubLanStatus(JsonObject out){
  const uint32_t now=millis();out["ready"]=hubReady();out["transport_wait"]=hubLanWaitReason;out["byte_heap"]=hubByteHeap();out["byte_block"]=hubByteBlock();
  JsonArray rows=out["devices"].as<JsonArray>();if(rows.isNull())rows=out.createNestedArray("devices");
  for(const auto &peer:hubLanDiscovery.peers){
    if(peer.id.empty())continue;JsonObject row=rows.createNestedObject();
    row["device_id"]=peer.id;row["model"]=peer.model;row["variant"]=peer.variant;row["firmware"]=peer.firmware;
    row["ip"]=peer.ip;row["port"]=peer.port;row["compatible"]=true;
    row["registered"]=hubLanRegistered(peer);row["paired"]=hubLanPaired(peer.id);row["online"]=peer.online(now);
    row["code"]=!peer.online(now)?"offline":!hubLanRegistered(peer)?"not_registered":!hubLanPaired(peer.id)?"auth_required":!hubLanRouteConfirmed(peer)?"route_changed":"ready";
  }
}
// mdns_free() owns/frees outstanding async searches. Drop our borrowed handle
// before MDNS.end(), so the next connection cannot poll freed SDK memory.
static void hubLanMdnsEnding(){hubLanSearch=nullptr;hubLanNextDiscovery=0;}
static void hubLanDiscover(uint32_t now){
  if(hubLanSearch){
    mdns_result_t *results=nullptr;
    if(!mdns_query_async_get_results(hubLanSearch,0,&results))return;
    mdns_query_async_delete(hubLanSearch);hubLanSearch=nullptr;
    for(auto *result=results;result;result=result->next){
      if(!result->service_type||strcmp(result->service_type,LAN_V4_MDNS_SERVICE)||!result->proto||strcmp(result->proto,LAN_V4_MDNS_PROTO))continue;
      if(result->port!=LAN_V4_PORT||result->txt_count>16||!result->txt||!result->txt_value_len)continue;
      std::map<std::string,std::string> txt;bool duplicate=false;
      for(size_t i=0;i<result->txt_count;i++){
        const char *key=result->txt[i].key,*value=result->txt[i].value;
        if(!key||!value||strlen(key)>32||result->txt_value_len[i]>64||!txt.emplace(key,std::string(value,result->txt_value_len[i])).second){duplicate=true;break;}
      }
      if(duplicate||txt["id"]==deviceId.c_str())continue;
      for(auto *address=result->addr;address;address=address->next){
        if(address->addr.type!=IPADDR_TYPE_V4)continue;
        const String ip=IPAddress(address->addr.u_addr.ip4.addr).toString();
        if(hubLanDiscovery.observe(txt,ip.c_str(),result->port,now))break;
      }
    }
    mdns_query_results_free(results);
  }
  if(WiFi.status()!=WL_CONNECTED||!due(now,hubLanNextDiscovery))return;
  // Async IDF API: never block local buttons/HAP for a synchronous PTR query.
  hubLanNextDiscovery=now+30000;
  hubLanSearch=mdns_query_async_new(nullptr,LAN_V4_MDNS_SERVICE,LAN_V4_MDNS_PROTO,MDNS_TYPE_PTR,1800,iotcloud::HubLanDiscovery::Capacity,nullptr);
}
static iotcloud::HubLanClient hubLanClient;
static iotcloud::HubLanQueue hubLanQueue;
static uint32_t hubLanBoot=0;
static bool hubLanRequestStatus=false;
static std::string hubLanRequestId;
static uint32_t hubLanNextStatus[iotcloud::HubLanDiscovery::Capacity]={};
static bool hubLanRouteConfirmed(const iotcloud::HubLanDiscovery::Peer &peer){
  for(JsonObjectConst entry:config["lan_peers"].as<JsonArrayConst>())
    if(entry["peer"]==peer.id&&entry["ip"]==peer.ip)return true;
  return false;
}
static void hubLanPinnedS30(){
  // S30 has a fixed binary v4 contract. A fresh authenticated session at an
  // explicitly paired IP also works across subnets where mDNS cannot travel.
  const uint32_t now=millis(); // UDP receipts may be newer than loop's timestamp.
  for(JsonObjectConst device:config["hub"]["devices"].as<JsonArrayConst>()){
    if(device["model"]!="s30-v1b"||device["status"]!="active")continue;
    const std::string id=device["mac"]|"";
    lc_job *job=lc_find(&lanClient,id.c_str(),false);
    if(!job||job->phase!=LC_READY||job->epoch!=ph_auth_credential_epoch(&localAuth)||!(job->scopes&PH_AUTH_SCOPE_CONTROL)||!hubLanPaired(id)||hubLanDiscovery.find(id,now))continue;
    if(uint32_t(now-job->ready)>=90000){lc_resume(job,&lanOps);continue;}
    iotcloud::HubLanDiscovery::Peer peer;
    peer.id=id;peer.model="s30-v1b";peer.ip=job->ip;peer.port=LAN_V4_PORT;peer.seen=job->ready;
    if(!hubLanRouteConfirmed(peer))continue;
    iotcloud::HubLanDiscovery::Peer *slot=nullptr;
    for(auto &entry:hubLanDiscovery.peers)if(entry.id==id){slot=&entry;break;}
    if(!slot)for(auto &entry:hubLanDiscovery.peers)if(entry.id.empty()||!entry.online(now)){slot=&entry;break;}
    if(slot)*slot=std::move(peer);
  }
}
static void hubLanReset(){hubHttpCommand.cancel("cancelled");hubLanQueue.clear();hubLanClient.reset();}
static void hubDeviceMetadata(JsonObject row){
  const std::string id=row["mac"]|"";
  row["wire_version"]=1;row["default_wire_format"]="msgpack";
  row.createNestedArray("wire_formats").add("msgpack");
  if(id==deviceId.c_str()){
    row["firmware_variant"]=DAIKIN_VARIANT;row["firmware_version"]=version;
    row["online"]=true;row["paired"]=true;row["route_confirmed"]=true;
    row["ip"]=WiFi.localIP().toString();return;
  }
  row["online"]=false;row["paired"]=hubLanPaired(id);row["route_confirmed"]=false;
  for(const auto &peer:hubLanDiscovery.peers)if(peer.id==id){
    row["model"]=peer.model;
    if(!peer.variant.empty())row["firmware_variant"]=peer.variant;
    if(!peer.firmware.empty())row["firmware_version"]=peer.firmware;
    row["online"]=peer.online(millis());row["route_confirmed"]=hubLanRouteConfirmed(peer);row["ip"]=peer.ip;break;
  }
}
static void hubLanObserveDiscovery(const iotcloud::HubLanDiscovery::Peer &peer){
  if(peer.variant.empty()||peer.firmware.empty())return; // Pinned S30 already selects its binary codec.
  DynamicJsonDocument doc(1024);doc["schema"]=2;doc["model"]=peer.model;doc["protocol"]="tmcp";doc["protocol_version"]=2;doc["version"]="v2";
  doc["device_id"]=peer.id;doc["firmware_version"]=peer.firmware;doc["variant"]=peer.variant;doc["wire_version"]=1;doc["default_wire_format"]="msgpack";doc.createNestedArray("wire_formats").add("msgpack");
  std::string bytes;serializeMsgPack(doc,bytes);iotcloud::hubWire.observe(hubService.prefix()+"discovery/"+peer.id,bytes);
}
static const char *hubLanStart(const std::string &route,const std::string &body,bool retain,iotcloud::HubLanClient::Guard guard=iotcloud::HubLanClient::Guard()){
  if(retain||body.size()>LAN_V4_REQUEST_MAX)return "invalid_params";
  if(guard&&!guard())return "unauthorized";
  if(!hubReady()||otaActive){hubLanWaitReason="not_ready";return "busy";}
  if(hubLanClient.busy()){hubLanWaitReason="inflight";return "busy";}
  if(!hubAllocationReady(body.size()+LAN_V4_RESPONSE_MAX+4096,LAN_V4_RESPONSE_MAX+32)){hubLanWaitReason="heap";return "busy";}
  const uint32_t now=millis();
  for(const auto &peer:hubLanDiscovery.peers){
    if(!peer.online(now)||route!=hubService.prefix()+peer.model+"/"+peer.id+"/command")continue;
    if(!hubLanRegistered(peer)||!hubLanPaired(peer.id)||!hubLanRouteConfirmed(peer))return "auth_required";
    ph_value root,action,params;
    if(!phv_parse(PH_WIRE_MSGPACK,body.data(),body.size(),&root)||root.kind!=PHV_MAP||!phv_keys(&root,"|action||params||request_id|")||!phv_get(&root,"action",&action)||action.kind!=PHV_TEXT||!phv_get(&root,"params",&params)||params.kind!=PHV_MAP)return "invalid_params";
    initLanClient();uint8_t token[16]={};
    const bool authorized=lc_token(&lanClient,&lanOps,peer.id.c_str(),peer.ip.c_str(),PH_AUTH_SCOPE_CONTROL,token);
    if(!authorized){hubLanWaitReason="session_pending";memset(token,0,sizeof(token));return "busy";}
    hubLanObserveDiscovery(peer);
    ph_value requestId;char id[65]={};
    if(phv_get(&root,"request_id",&requestId)&&!phv_text(&requestId,id,sizeof(id))){memset(token,0,sizeof(token));return "invalid_params";}
    const bool status=phv_equal_text(&action,"status.get");
    const bool started=hubLanClient.begin(deviceId.c_str(),hubLanBoot,peer.id,peer.ip,peer.port,token,route,body,now,std::move(guard));
    if(started){hubLanWaitReason="inflight";hubLanRequestStatus=status;hubLanRequestId=id;}
    memset(token,0,sizeof(token));return started?nullptr:"busy";
  }
  return "offline";
}
// A transport failure is a correlated result, not a silent lost command.
static void hubLanFailed(const std::string &route,const std::string &body,const char *reason){
  if(hubHttpCommand.matches(route,body)){
    hubHttpCommand.failed(route,body,reason);return;
  }
  ph_value root,id;char requestId[65]={};
  if(route.size()<8||route.compare(route.size()-8,8,"/command")||!phv_parse(PH_WIRE_MSGPACK,body.data(),body.size(),&root)||
     !phv_get(&root,"request_id",&id)||!phv_text(&id,requestId,sizeof(requestId)))return;
  unsigned char bytes[256];ph_buf buffer;ph_writer w;
  if(!phw_init_fixed(&w,PH_WIRE_MSGPACK,&buffer,bytes,sizeof(bytes)))return;
  const char *code=!strcmp(reason,"busy")?"busy":!strcmp(reason,"invalid_params")?"invalid_params":!strcmp(reason,"auth_required")?"auth_required":"transport_error";
  phw_begin(&w,nullptr,false);phw_text(&w,"code",code);phw_text(&w,"request_id",requestId);
  phw_begin(&w,"data",false);phw_text(&w,"reason",reason);phw_end(&w);phw_end(&w);
  size_t n=phw_finish_fixed(&w);if(n)hubDeviceBus.publish(route.substr(0,route.size()-8)+"/result",std::string(reinterpret_cast<const char*>(bytes),n),false,iotcloud::HubDeviceBus::Origin::Local);
}
static bool hubLanSend(const std::string &route,const std::string &body,bool retain){
  if(retain)return false;
  // Discovery and a stale bridge mapping do not grant control ownership.
  // In particular, an unpaired mapping may share a directly connected device's
  // MQTT topics. Do not impersonate that device with an unsolicited error.
  bool owned=false;
  for(const auto &peer:hubLanDiscovery.peers){
    if(route==hubService.prefix()+peer.model+"/"+peer.id+"/command" &&
       hubLanRegistered(peer)&&hubLanPaired(peer.id)&&hubLanRouteConfirmed(peer)){
      owned=true;break;
    }
  }
  if(!owned)return false;
  if(body.empty()||body.size()>LAN_V4_REQUEST_MAX){hubLanFailed(route,body,"invalid_params");return false;}
  if(!hubReady()||otaActive||!hubAllocationReady(body.size()+4096)||!hubLanQueue.push(route,body,millis())){
    hubLanFailed(route,body,"busy");return false;
  }
  return true;
}
static bool hubLanPacket(const ph_value *root,const char *ip,uint16_t port){
  ph_value op;if(!phv_get(root,"op",&op)||!phv_equal_text(&op,"result"))return false;
  ph_value version;int64_t wire;if(!phv_get(root,"v",&version)||!phv_int(&version,&wire)||wire!=4)return false;
  lan_v4_packet packet={};if(!lan_v4_decode_value(root,&packet))return true;
  const bool received=hubLanClient.receive(packet,ip,port,millis());
  if(received&&!strcmp(hubLanClient.lastCode,"auth_required")){
    lc_job *job=lc_find(&lanClient,packet.src,false);
    if(job&&job->phase==LC_READY&&job->epoch==lanOps.epoch()&&!memcmp(job->token,packet.token,16)){
      // A reboot drops the peer's session. Renew the rejected token for the
      // next command; the completed failure must never replay a write.
      memset(job->token,0,sizeof(job->token));lc_resume(job,&lanOps);
    }
  }
  return true;
}
static void hubLanComplete(const std::string &command,const void *bytes,size_t length){
  if(!hubReady())return;
  const bool status=hubLanRequestStatus;
  // The client already bound this owned route to the authenticated peer. Its
  // fixed MAC suffix avoids allocating route strings for every inventory slot.
  for(auto &peer:hubLanDiscovery.peers)if(!peer.id.empty()&&!memcmp(command.data()+command.size()-20,peer.id.data(),12)){
    peer.seen=millis();
    // Identity-bearing receipts refresh the actual firmware after OTA and for
    // fixed-IP peers whose mDNS metadata cannot travel across subnets.
    {
      ph_value root,value,data;char firmware[65],variant[33];
      if(phv_parse(PH_WIRE_MSGPACK,bytes,length,&root)&&
         phv_get(&root,"code",&value)&&phv_equal_text(&value,"ok")&&
         phv_get(&root,"request_id",&value)&&phv_equal_text(&value,hubLanRequestId.c_str())&&
         phv_get(&root,"data",&data)&&
         phv_get(&data,"device_id",&value)&&phv_equal_text(&value,peer.id.c_str())&&
         phv_get(&data,"model",&value)&&phv_equal_text(&value,peer.model.c_str())&&
         phv_get(&data,"firmware_version",&value)&&phv_text(&value,firmware,sizeof(firmware))&&firmware[0]&&
         phv_get(&data,"firmware_variant",&value)&&phv_text(&value,variant,sizeof(variant))&&variant[0]){
        peer.firmware=firmware;peer.variant=variant;
      }
    }
    break;
  }
  if(hubHttpCommand.expects(command,hubLanRequestId))hubHttpCommand.complete(command,bytes,length);
  // The router validates the ID before invoking any bus callback that could
  // start another command; no owned copy of the ID is needed for dispatch.
  iotcloud::routeHubLanResult(hubDeviceBus,command,bytes,length,status,hubLanRequestId);
}
static void initHubLan(){
  hubLanBoot=sensorBoot;
  hubLanClient.authorize=[](const std::string &id,const std::string &ip,uint16_t port,const uint8_t *token){
    if(!udpRunning)return false;
    const auto *peer=hubLanDiscovery.find(id,millis());
    if(!peer||peer->ip!=ip||peer->port!=port||!hubLanRegistered(*peer)||!hubLanPaired(id)||!hubLanRouteConfirmed(*peer))return false;
    lc_job *job=lc_find(&lanClient,id.c_str(),false);
    return job&&job->phase==LC_READY&&job->epoch==ph_auth_credential_epoch(&localAuth)&&(job->scopes&PH_AUTH_SCOPE_CONTROL)&&ip==job->ip&&!memcmp(job->token,token,16);
  };
  hubLanClient.send=[](const std::string &ip,uint16_t port,const void *bytes,size_t length){
    IPAddress address;if(!address.fromString(ip.c_str())||!sensorUdp.beginPacket(address,port))return false;
    return sensorUdp.write(static_cast<const uint8_t*>(bytes),length)==length&&sensorUdp.endPacket()==1;
  };
  hubLanClient.failed=hubLanFailed;
  hubLanClient.complete=[](const std::string &command,const void *bytes,size_t length){hubLanComplete(command,bytes,length);};
  hubService.lanOperation=[](const std::string &op,JsonObjectConst input,JsonObject output)->const char*{
    if(op=="status")return lanPairStatus(input["peer"]|"",output)?"ok":"invalid_params";
    const char *code="invalid_params";
    if(op=="pair")lanPairStart(input["peer"]|"",input["ip"]|"",input["password"]|"",input["scopes"]|0,&code);
    else if(op=="unpair")lanUnpairStart(input["peer"]|"",&code);
    return code;
  };
}
static void pollHubLan(uint32_t now){
  if(hubRestartPending()){hubLanReset();return;}
  if(otaActive){hubLanReset();return;}
  // Also called inside HomeKit's bounded wait so UDP receipts can complete.
  pollSessions();pollLanPairing();hubLanClient.tick(now);hubLanDiscover(now);hubLanPinnedS30();
  if(!hubReady())return;
  now=millis(); // Commands may have been enqueued after the loop timestamp.
  hubLanQueue.pollGuarded(now,hubLanClient.busy(),[](const std::string &route,const std::string &body,const iotcloud::HubLanQueue::Guard &guard){return hubLanStart(route,body,false,guard);},hubLanFailed);
  if(hubLanClient.busy()||hubLanQueue.size())return;
  for(size_t i=0;i<hubLanDiscovery.peers.size();i++){
    const auto &peer=hubLanDiscovery.peers[i];
    if(!peer.online(now)||!due(now,hubLanNextStatus[i])||!hubLanRegistered(peer)||!hubLanPaired(peer.id)||!hubLanRouteConfirmed(peer))continue;
    hubLanNextStatus[i]=now+5000;
    // Refresh even when HomeKit is disabled: relay/cloud consumers need live
    // measured state independently of whether a HAP accessory is enabled.
    DynamicJsonDocument request(384);request["action"]="status.get";request.createNestedObject("params");
    request["request_id"]=std::string("lan-")+std::to_string(hubLanBoot)+"-"+std::to_string(hubLanClient.lastId+1);
    std::string body;serializeMsgPack(request,body);hubLanStart(hubService.prefix()+peer.model+"/"+peer.id+"/command",body,false);break;
  }
}
// Return true for this route, including all terminal admission errors.
static bool hubHttpCommandStart(){
  const std::string prefix="/api/hub/devices/",suffix="/command";
  const auto &request=hubHttpRequest;const auto &path=request.path;
  if(path.compare(0,prefix.size(),prefix))return false;
  auto error=[&](int status,const char *code,const std::string &id){
    DynamicJsonDocument reply(256);reply["code"]=code;if(!id.empty())reply["request_id"]=id;
    std::string text;serializeJson(reply,text);hubHttpStatus=status;webResult=text.c_str();
  };
  if(path.size()!=prefix.size()+12+suffix.size()||path.compare(path.size()-suffix.size(),suffix.size(),suffix)){
    error(404,"not_found","");return true;
  }
  const std::string id=path.substr(prefix.size(),12);
  if(!iotcloud::HubLanDiscovery::identity(id)){error(400,"invalid_params","");return true;}
  if(request.method!="POST"){error(405,"method_not_allowed","");return true;}
  // Keep original MessagePack bytes through HTTP -> queue -> UDP.
  const std::string &body=request.body;std::string requestId;
  if(!iotcloud::HubHttpCommand::parse(body,requestId)){error(400,"invalid_params","");return true;}
  const ph_auth_context context=webAuthContext;const uint32_t admitted=millis();
  iotcloud::HubHttpCommand::Guard guard=[context](){return localAuthContextValid(&context);};
  if(!guard()){error(401,"unauthorized",requestId);return true;}
  // Keep the aggregate budget/reserve. It spans separate response buffers,
  // not one contiguous allocation. Response assembly/ownership is bounded by
  // LAN_V4_RESPONSE_MAX; state routing copies the validated subtree directly.
  if(!hubReady()||otaActive||!hubAllocationReady(body.size()+2*LAN_V4_RESPONSE_MAX+4096,LAN_V4_RESPONSE_MAX+32)){
    error(503,"busy",requestId);return true;
  }
  if(id==deviceId.c_str()){
    const std::string route=hubService.prefix()+"daikin/"+id+"/command";
    const char *reason=hubHttpCommand.begin(route,body,guard,admitted);
    if(reason){error(!strcmp(reason,"conflict")?409:503,reason,requestId);return true;}
    // Local execution is already on loop(), with the common HTTP context.
    const String result=execute(String(body.data(),body.size()));
    hubHttpCommand.complete(route,result.c_str(),result.length());hubHttpDeferred=true;return true;
  }
  if(!udpRunning){error(503,"offline",requestId);return true;}
  const auto *peer=hubLanDiscovery.find(id,millis());
  if(!peer){error(503,"offline",requestId);return true;}
  if(!hubLanRegistered(*peer)){error(403,"not_registered",requestId);return true;}
  if(!hubLanPaired(id)){error(403,"auth_required",requestId);return true;}
  if(!hubLanRouteConfirmed(*peer)){error(409,"route_changed",requestId);return true;}
  const std::string route=hubService.prefix()+peer->model+"/"+id+"/command";
  const char *reason=hubHttpCommand.begin(route,body,guard,admitted);
  if(reason){error(!strcmp(reason,"unauthorized")?401:!strcmp(reason,"conflict")?409:!strcmp(reason,"invalid_params")?400:503,reason,requestId);return true;}
  hubHttpDeferred=true;
  if(!hubLanQueue.push(route,body,admitted,guard))hubHttpCommand.failed(route,body,"busy");
  return true;
}
static void pollHubHttpCommand(uint32_t now){
  if(!hubHttpDeferred)return;
  hubHttpCommand.tick(now);
  std::string bytes;int status;
  if(!hubHttpCommand.take(bytes,status))return;
  hubHttpStatus=status;
  webResult="";
  if(!webResult.reserve(bytes.size())||!webResult.concat(bytes.data(),bytes.size())){
    hubHttpStatus=503;webResult="{\"code\":\"busy\"}";
  }
  portENTER_CRITICAL(&webMux);hubHttpDeferred=false;webDone=true;portEXIT_CRITICAL(&webMux);
}
