/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "port_internal.h"
#include "../common/connection_services_mp.h"
#include "port.h"
#include "../protocol/httpd/http.h"
#include "../protocol/http_cors.h"
#include "web.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef PH_HTTP_PORT
#define PH_HTTP_PORT 80
#endif
extern int PH_BL_CopyLocalIPAddress(char *out,size_t capacity);
/* The shared HTTP core grants one response/body lease across all idle sockets.
 * These bounded buffers live until release(), including partial sends. */
static unsigned char input[PH_INPUT_MAX],output[PH_OUTPUT_MAX];
static size_t used;
static ph_wire_format format;
static bool authenticated;
static ph_auth_context request_auth;
static bool route_is(const ph_http_request *r,const char *path) {
 size_t n=strcspn(r->path,"?");return strlen(path)==n&&!memcmp(r->path,path,n);
}
size_t bl_error(void *out,size_t cap,ph_wire_format f,const char *code) {
 ph_writer w;struct printbuf b;phw_init_fixed(&w,f,&b,out,cap);phw_begin(&w,NULL,false);
 phw_text(&w,"code",code);phw_text(&w,"message",code);phw_begin(&w,"data",false);phw_end(&w);phw_end(&w);
 return phw_finish_fixed(&w);
}
static void response(ph_http_exchange *x,unsigned status,size_t n) {
 x->response.status=status;x->response.type=ph_wire_mime(format);x->response.body=output;x->response.length=n;
}
static ph_http_action fail(ph_http_exchange *x,unsigned status,const char *code) {
 response(x,status,bl_error(output,sizeof(output),format,code));return PH_HTTP_REPLY;
}
static bool local_origin(const char *origin) {
 if(!*origin||!strcmp(origin,"http://192.168.0.1")||*phicomm_cors_headers(origin))return true;
 char ip[16],own[80];if(!PH_BL_CopyLocalIPAddress(ip,sizeof(ip)))return false;
 if(PH_HTTP_PORT==80)snprintf(own,sizeof(own),"http://%s",ip);
 else snprintf(own,sizeof(own),"http://%s:%u",ip,(unsigned)PH_HTTP_PORT);
 size_t n=strlen(own);
 return !strcmp(origin,own)||(PH_HTTP_PORT==80&&!strncmp(origin,own,n)&&!strcmp(origin+n,":80"));
}
static bool context_valid_locked(unsigned scopes) {
 return authenticated&&request_auth.owner==&bl_auth&&ph_auth_context_valid(&request_auth,scopes);
}
static bool authenticate(const char *authorization) {
 bool ok;
 bl_lock();
 ok=ph_auth_http_check(&bl_auth,authorization,&request_auth)&&ph_auth_context_valid(&request_auth,PH_AUTH_SCOPE_CONTROL);
 bl_unlock();return ok;
}
static ph_http_action begin(ph_http_exchange *x) {
 const ph_http_request *r=x->request;used=0;authenticated=false;memset(&request_auth,0,sizeof(request_auth));
 format=r->have_accept==1&&ph_binary_format(r->accept_format)?r->accept_format:
  r->have_type==1&&ph_binary_format(r->content_format)?r->content_format:PH_WIRE_MSGPACK;
 x->response.cors=phicomm_cors_headers(r->origin);
 if(!strcmp(r->method,"OPTIONS")) {
  if(!*x->response.cors)return fail(x,403,"forbidden_origin");
  return fail(x,200,"ok");
 }
 if(!local_origin(r->origin))return fail(x,403,"forbidden_origin");
 if(!bl_ready)return fail(x,503,"not_ready");
 bl_lock();bool basic=bl_http_basic();bl_unlock();
 if(basic&&!ph_http_basic_path(r->path))return fail(x,503,"busy");
 authenticated=authenticate(r->authorization);
 bool home=route_is(r,"/")||route_is(r,"/index.html");
 if(home) {
  if(strcmp(r->method,"GET")&&strcmp(r->method,"HEAD"))return fail(x,405,"method_not_allowed");
  x->response.status=200;x->response.type="text/html; charset=utf-8";x->response.body=ph_web;x->response.length=sizeof(ph_web);
  x->response.gzip=true;x->response.suppress_body=!strcmp(r->method,"HEAD");return PH_HTTP_REPLY;
 }
 if(strncmp(r->path,"/api/v1/",8))return fail(x,404,"not_found");
 if(r->have_accept && (r->have_accept!=1||!ph_binary_format(r->accept_format)))return fail(x,406,"not_acceptable");
 if(route_is(r,"/api/v1/auth/status")&&!strcmp(r->method,"GET")) {
  ph_writer w;struct printbuf b;phw_init_fixed(&w,format,&b,output,sizeof(output));phw_begin(&w,NULL,false);
  bl_lock();phw_bool(&w,"password_required",*CFG_GetWebPassword()!=0);phw_bool(&w,"authenticated",context_valid_locked(PH_AUTH_SCOPE_CONTROL));bl_unlock();phw_end(&w);
  response(x,200,phw_finish_fixed(&w));return PH_HTTP_REPLY;
 }
 bool login=route_is(r,"/api/v1/auth/login");
 bool info=route_is(r,"/api/v1/info")&&!strcmp(r->method,"GET");
 if(!authenticated&&!login&&!info)return fail(x,401,"unauthorized");
 if(!strcmp(r->method,"GET")) {
  const char *action=route_is(r,"/api/v1/info")?"info.get":route_is(r,"/api/v1/status")?"status.get":
   route_is(r,"/api/v1/capabilities")?"capabilities.get":route_is(r,"/api/v1/config")?"config.get":
   route_is(r,"/api/v1/diagnostics")?"diagnostics.get":NULL;
  if(!action)return fail(x,404,"not_found");
  ph_writer w;struct printbuf b;phw_init_fixed(&w,format,&b,output,sizeof(output));
  phw_begin(&w,NULL,false);phw_text(&w,"code","ok");phw_text(&w,"message","ok");phw_begin(&w,"data",false);
  bl_lock();
  if(!info&&!context_valid_locked(PH_AUTH_SCOPE_CONTROL)){bl_unlock();return fail(x,401,"unauthorized");}
  if(!strcmp(action,"info.get")){
   unsigned char bytes[768];size_t k=ph_query(&bl_device,action,PH_WIRE_MSGPACK,bytes,sizeof(bytes));
   if(k)phw_cached_fields(&w,bytes,k);else w.failed=true;
  }else if(!strcmp(action,"capabilities.get"))ph_capabilities(&bl_device,&w);
  else if(!strcmp(action,"diagnostics.get"))ph_diagnostics(&bl_device,&w);
  else ph_status(&bl_device,&w);
  bl_unlock();phw_end(&w);phw_end(&w);size_t n=phw_finish_fixed(&w);
  if(!n)return fail(x,503,"busy");response(x,200,n);return PH_HTTP_REPLY;
 }
 if(strcmp(r->method,"POST"))return fail(x,405,"method_not_allowed");
 if(!route_is(r,"/api/v1/command")&&!route_is(r,"/api/v1/auth/login")&&!route_is(r,"/api/v1/auth/logout"))return fail(x,404,"not_found");
 if(r->have_type!=1||!ph_binary_format(r->content_format))return fail(x,415,"unsupported_media_type");
 if(!r->have_length||!r->length||r->length>PH_INPUT_MAX)return fail(x,413,"invalid_length");
 x->body_idle_ms=2000;x->body_total_ms=5000;return PH_HTTP_READ_BODY;
}
static bool body(ph_http_exchange *x,const void *p,size_t n) {
 (void)x;if(n>sizeof(input)-used)return false;memcpy(input+used,p,n);used+=n;return true;
}
static void complete(ph_http_exchange *x) {
 const ph_http_request *r=x->request;
 if(used!=r->length){fail(x,400,"incomplete_body");return;}
 if(route_is(r,"/api/v1/command")) {
  /* Keep the original context through body and lock waits. Check and execute
   * in one critical section, before any receipt or cached query is returned. */
  bl_lock();
  if(!context_valid_locked(PH_AUTH_SCOPE_CONTROL)){bl_unlock();fail(x,401,"unauthorized");return;}
  if(bl_http_basic()&&!ph_http_basic_command(r->content_format,input,used)){bl_unlock();fail(x,503,"busy");return;}
  bool admin=context_valid_locked(PH_AUTH_SCOPE_ADMIN);
  size_t n=ph_command(&bl_device,input,used,r->content_format,format,true,admin,output,sizeof(output));bl_unlock();
  if(!n)fail(x,400,"invalid_params");else response(x,200,n);return;
 }
 ph_value root,v;char password[33]={0},token[33]={0};bool ok=false,busy=false,password_required;
 if(!phv_parse(r->content_format,input,used,&root)||root.kind!=PHV_MAP){fail(x,400,"invalid_params");return;}
 bl_lock();
 if(route_is(r,"/api/v1/auth/logout")) {
  ok=!root.count&&context_valid_locked(PH_AUTH_SCOPE_CONTROL)&&ph_auth_http_logout(&bl_auth,r->authorization);
 } else if(phv_keys(&root,"|password|")&&phv_get(&root,"password",&v)&&phv_text(&v,password,sizeof(password))) {
  ph_auth_login_result result=ph_auth_http_login_result(&bl_auth,password,token);
  ok=result==PH_AUTH_LOGIN_OK;busy=result==PH_AUTH_LOGIN_BUSY;
 }
 password_required=*CFG_GetWebPassword()!=0;bl_unlock();memset(password,0,sizeof(password));
 if(!ok){fail(x,busy?503:401,busy?"busy":"unauthorized");return;}
 ph_writer w;struct printbuf b;phw_init_fixed(&w,format,&b,output,sizeof(output));phw_begin(&w,NULL,false);
 phw_text(&w,"code","ok");phw_begin(&w,"data",false);
 phw_text(&w,"token",token);phw_text(&w,"token_type","Bearer");phw_u32(&w,"expires_in",PH_AUTH_IDLE_MS/1000);
 phw_bool(&w,"password_required",password_required);phw_end(&w);phw_end(&w);
 response(x,200,phw_finish_fixed(&w));memset(token,0,sizeof(token));
}
static void release(ph_http_exchange *x,bool sent) {(void)x;(void)sent;memset(input,0,used);used=0;authenticated=false;memset(&request_auth,0,sizeof(request_auth));}
static unsigned admission(void) {
 if(!bl_ready)return 0;
 bl_lock();bool upgrading=bl_http_basic();bl_unlock();
 return upgrading?2:PH_HTTP_CLIENT_SLOTS;
}
const ph_http_app bl_http_app={begin,NULL,body,complete,release,admission};
