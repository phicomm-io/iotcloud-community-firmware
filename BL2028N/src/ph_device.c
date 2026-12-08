/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "device.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "../protocol/diagnostics_ids.h"
bool ph_binary_format(ph_wire_format f) { return f == PH_WIRE_MSGPACK || f == PH_WIRE_CBOR; }
void ph_settings_default(ph_settings *s) {
    memset(s, 0, sizeof(*s)); s->magic = PH_STORE_MAGIC; s->indicator = 1; s->report_seconds=30; strcpy(s->name,"S30M-V1B"); strcpy(s->socket_name,"S30M-V1B");
    s->coefficients[0]=PH_METER_DEFAULT_VOLTAGE_COEFFICIENT;
    s->coefficients[1]=PH_METER_DEFAULT_CURRENT_COEFFICIENT;
    s->coefficients[2]=PH_METER_DEFAULT_POWER_COEFFICIENT;
    s->timezone=480;strcpy(s->ntp_host,"pool.ntp.org");s->power_next_id=1;ph_auth_store_empty(&s->auth);
}
static bool time_rule_valid(const ph_schedule_task *t) {
    const ph_schedule_action *a=&t->action;
    if(t->enabled>1||t->once>1||t->state>3||a->value>1||a->speed||a->red||a->green||a->blue||a->reserved)return false;
    if(a->kind==PH_AUTO_OUTLET){if(a->target!=0&&a->target!=255)return false;}
    else if(a->target||!(a->kind==PH_AUTO_CHILD_LOCK||a->kind==PH_AUTO_INDICATOR||a->kind==PH_AUTO_REBOOT)||
            (a->kind==PH_AUTO_REBOOT&&a->value))return false;
    return t->once?(!t->days&&!t->minute&&t->at>=1577836800u&&t->at<=INT32_MAX):
        (t->days&&t->days<=127&&t->minute<1440&&!t->at);
}
static bool ntp_host_valid(const char *host) {
    size_t n=0;for(;n<64&&host[n];++n){unsigned char c=host[n];
        if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='-'))return false;}
    return n&&n<64;
}
bool ph_settings_valid(const ph_settings *s) {
    if(!s || !s->power_next_id || s->last_relay>1 || s->reserved)return false;
    if(s->timezone< -720||s->timezone>840||s->time_reserved||!ntp_host_valid(s->ntp_host))return false;
    for(unsigned i=0;i<PH_TIME_RULES_MAX;i++)if(s->time_rules[i].id){
        if(!time_rule_valid(&s->time_rules[i]))return false;
        for(unsigned j=0;j<i;j++)if(s->time_rules[j].id==s->time_rules[i].id)return false;
        for(unsigned j=0;j<PH_POWER_RULES_MAX;j++)if(s->power_rules[j].id==s->time_rules[i].id)return false;
    }
    for(unsigned i=0;i<PH_POWER_RULES_MAX;i++)if(s->power_rules[i].id){
        if(!ph_power_rule_valid(&s->power_rules[i],1))return false;
        for(unsigned j=0;j<i;j++)if(s->power_rules[j].id==s->power_rules[i].id)return false;
    }
    return s->magic == PH_STORE_MAGIC && s->revision <= INT32_MAX &&
        s->report_seconds>=1 && s->report_seconds<=3600 && memchr(s->name,0,sizeof(s->name)) && memchr(s->socket_name,0,sizeof(s->socket_name)) &&
        s->child_lock <= 1 && s->indicator <= 1 && s->power_on <= PH_BOOT_RESTORE &&
        s->calibrated <= 1 && isfinite(s->energy_kwh) && s->energy_kwh>=0 && s->energy_kwh<=1e9 &&
        isfinite(s->coefficients[0]) && s->coefficients[0]>=0.001 && s->coefficients[0]<=100 &&
        isfinite(s->coefficients[1]) && s->coefficients[1]>=0.001 && s->coefficients[1]<=100 &&
        isfinite(s->coefficients[2]) && s->coefficients[2]>=0.001 && s->coefficients[2]<=100 && ph_auth_store_valid(&s->auth);
}
bool ph_settings_migrate_meter_defaults(ph_settings *s) {
    /* Only the exact, never-edited community defaults are eligible. Any
     * explicit calibration, even one equal to the old defaults, wins. */
    if (!ph_settings_valid(s) || s->calibrated || s->coefficients[0]!=1.88 ||
        s->coefficients[1]!=1.0 || s->coefficients[2]!=1.88) return false;
    s->coefficients[0]=PH_METER_DEFAULT_VOLTAGE_COEFFICIENT;
    s->coefficients[1]=PH_METER_DEFAULT_CURRENT_COEFFICIENT;
    s->coefficients[2]=PH_METER_DEFAULT_POWER_COEFFICIENT;
    return true;
}
static bool mac_valid(const char *s) {
    if (!s || strlen(s) != 12) return false;
    for (unsigned i = 0; i < 12; ++i)
        if (!((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'f'))) return false;
    return true;
}
bool ph_topic_root(const char *username, const char *mac, char *out, size_t n) {
    char scope[131] = "local";
    if (!username || !mac_valid(mac) || strlen(username) > 64) return false;
    if (*username) {
        static const char h[] = "0123456789abcdef"; size_t i;
        scope[0] = 'u'; scope[1] = '_';
        for (i = 0; username[i]; ++i) { unsigned c = (unsigned char)username[i]; scope[2+i*2] = h[c>>4]; scope[3+i*2] = h[c&15]; }
        scope[2+i*2] = 0;
    }
    int used = snprintf(out, n, "phicomm/v2/%s/" PH_MODEL "/%s", scope, mac);
    return used > 0 && (size_t)used < n;
}
bool ph_device_init(ph_device *d, const ph_device_ops *ops, const ph_settings *s,
                    const char *mac, const char *version, uint32_t boot) {
    if (!d || !ops || !ops->now || !ops->save || !ops->relay || !mac_valid(mac) || !version || strlen(version) >= sizeof(d->version) || !boot) return false;
    memset(d, 0, sizeof(*d)); d->ops = *ops;
    if (s && ph_settings_valid(s)) d->settings = *s; else ph_settings_default(&d->settings);
    strcpy(d->mac, mac); strcpy(d->version, version); d->boot = boot;
    ph_meter_init(&d->meter,d->settings.energy_kwh);
    d->relay = d->settings.power_on==PH_BOOT_RESTORE?d->settings.last_relay:d->settings.power_on==PH_BOOT_ON;
    d->ops.relay(d->ops.user, d->relay); return true;
}
static void identity(ph_device *d, ph_writer *w) {
    phw_text(w, "name", d->settings.name);
    phw_text(w, "model", PH_MODEL); phw_text(w, "hardware", "ORVIBO S30M-V1B / BL2028N");
    phw_text(w, "model_name", "S30M-V1B");phw_text(w, "manufacturer", "ORVIBO");
    phw_text(w, "project", "iotcloud");phw_text(w, "chip", "BK7231N");phw_text(w, "module", "BL2028N");
    phw_text(w, "device_id", d->mac); phw_text(w, "mac", d->mac);
    phw_text(w, "firmware_version", d->version); phw_text(w, "version", d->version);
    phw_text(w, "protocol", "openiot");phw_text(w, "command_protocol", "tmcp"); phw_u32(w, "protocol_version", 2);
    phw_u32(w,"api_version",1);phw_u32(w,"wire_version",1);
    phw_text(w,"variant","full");phw_text(w,"firmware_variant","full");phw_text(w,"default_wire_format","msgpack");
    phw_begin(w,"wire_formats",true);phw_text(w,NULL,"msgpack");phw_text(w,NULL,"cbor");phw_end(w);
}
uint32_t ph_clock_utc(ph_device *d) {
    /* Advance the anchor on every worker tick, so millisecond rollover never
     * loses the accumulated UTC; keep subsecond remainder. */
    uint32_t ms=d->ops.now(d->ops.user),elapsed=(uint32_t)(ms-d->utc_ms)/1000;
    if(!d->clock_valid)return 0;
    d->utc+=elapsed;d->utc_ms+=elapsed*1000u;return d->utc;
}
void ph_clock_sync(ph_device *d,uint32_t utc) {
    if(utc<1577836800u||utc>INT32_MAX)return;
    d->utc=utc;d->utc_ms=d->ops.now(d->ops.user);d->clock_valid=true;++d->sequence;
}
static void clock_fields(ph_device *d,ph_writer *w) {
    phw_int(w,"timezone_minutes",d->settings.timezone);phw_text(w,"ntp_host",d->settings.ntp_host);
    phw_bool(w,"time_synced",d->clock_valid);
    if(d->clock_valid)phw_u32(w,"utc_time",ph_clock_utc(d));else phw_null(w,"utc_time");
}
static void status_build(ph_device *d, ph_writer *w) {
    identity(d, w);
    phw_u32(w, "boot", d->boot); phw_u32(w, "sequence", d->sequence);
    phw_u32(w, "revision", d->settings.revision); phw_bool(w, "power", d->relay);
    phw_begin(w, "socket_states", true); phw_bool(w, NULL, d->relay); phw_end(w);
    phw_begin(w, "socket_names", true); phw_text(w, NULL, d->settings.socket_name); phw_end(w);
    phw_bool(w,"led_enabled",d->settings.indicator); phw_u32(w,"report_seconds",d->settings.report_seconds);
    phw_bool(w,"power_on",d->settings.power_on==PH_BOOT_ON);
    phw_text(w,"power_on_mode",d->settings.power_on==PH_BOOT_RESTORE?"restore":d->settings.power_on==PH_BOOT_ON?"on":"off");
    phw_number(w,"voltage_coefficient",d->settings.coefficients[0]);
    phw_number(w,"current_coefficient",d->settings.coefficients[1]);
    phw_number(w,"power_coefficient",d->settings.coefficients[2]);
    phw_bool(w, "child_lock", d->settings.child_lock); phw_bool(w, "indicator", d->settings.indicator);
    phw_bool(w, "power_metering_supported", true);
    ph_meter_write(&d->meter,w,d->ops.now(d->ops.user),d->settings.calibrated);
    if (d->ops.network_info) d->ops.network_info(d->ops.user, w);
}
void ph_status_cache_release(ph_device *d) {
    free(d->status_cache);d->status_cache=NULL;d->status_size=0;
}
void ph_status_cache_suspend(ph_device *d,bool enabled) {
    d->cache_suspended=enabled;
    if(enabled)ph_status_cache_release(d);
}
void ph_status_cache_budget(ph_device *d,size_t available,size_t reserve) {
    /* Admission includes the entire optional allocation. Repeated HTTP reads
     * cannot take back memory reserved by a pending MQTT result. */
    bool room=available>=reserve && available-reserve>=(d->status_cache?0u:PH_STATUS_CACHE_MAX);
    ph_status_cache_suspend(d,!room);
}
void ph_device_set_maintenance(ph_device *d,bool enabled) {
    d->maintenance=enabled;
    if(enabled)ph_status_cache_release(d);
}
void ph_status(ph_device *d,ph_writer *w) {
    clock_fields(d,w);
    unsigned fields=ph_meter_fields(&d->meter,d->ops.now(d->ops.user));
    uint32_t network=d->ops.network_stamp?d->ops.network_stamp(d->ops.user):0;
    /* OTA reclaims this optional cache. Polling must not allocate it again
     * while the downloader needs its stack, receive and flash buffers. */
    if(d->maintenance||d->cache_suspended||(d->ops.network_info&&!d->ops.network_stamp)){status_build(d,w);return;}
    if(!d->status_cache)d->status_cache=malloc(PH_STATUS_CACHE_MAX);
    if(!d->status_cache){status_build(d,w);return;}
    if(!d->status_size||d->cache_sequence!=d->sequence||d->cache_frames!=d->meter.frames||d->cache_fields!=fields||d->cache_network!=network){
        ph_writer cached;struct printbuf buffer;
        phw_init_fixed(&cached,PH_WIRE_MSGPACK,&buffer,d->status_cache,PH_STATUS_CACHE_MAX);
        phw_begin(&cached,NULL,false);status_build(d,&cached);phw_end(&cached);
        d->status_size=phw_finish_fixed(&cached);
        d->cache_sequence=d->sequence;d->cache_frames=d->meter.frames;d->cache_fields=fields;d->cache_network=network;++d->cache_builds;
        if(!d->status_size){ph_status_cache_release(d);status_build(d,w);return;}
    }
    phw_cached_fields(w,d->status_cache,d->status_size);
}
void ph_diag_uint(ph_writer *w,unsigned id,uint32_t value){phw_begin(w,NULL,true);phw_u32(w,NULL,id);phw_u32(w,NULL,value);phw_end(w);}
void ph_diag_int(ph_writer *w,unsigned id,int32_t value){phw_begin(w,NULL,true);phw_u32(w,NULL,id);phw_i32(w,NULL,value);phw_end(w);}
void ph_diagnostics(ph_device *d,ph_writer *w) {
    phw_u32(w,"schema",PH_DIAGNOSTICS_SCHEMA);phw_begin(w,"fields",true);
    ph_diag_uint(w,PH_DIAG_UPTIME_MS,d->ops.now(d->ops.user));
    ph_diag_uint(w,PH_DIAG_UPTIME_SECONDS,d->ops.now(d->ops.user)/1000);
    ph_diag_uint(w,PH_DIAG_METERING_RECEIVED_BYTES,d->meter.received_bytes);
    ph_diag_uint(w,PH_DIAG_METERING_FRAMES,d->meter.frames);
    ph_diag_uint(w,PH_DIAG_METERING_BAD_FRAMES,d->meter.bad_frames);
    ph_diag_uint(w,PH_DIAG_METERING_DISCONTINUITIES,d->meter.discontinuities);
    ph_diag_uint(w,PH_DIAG_STATUS_CACHE_BUILDS,d->cache_builds);
    if(d->ops.diagnostics)d->ops.diagnostics(d->ops.user,w);
    phw_end(w);
}
static const char *actions[] = {"info.get", "status.get", "capabilities.get", "diagnostics.get", "config.get", "config.set", "name.set", "power.get", "outlet.set", "indicator.set", "child_lock.set", "system.reboot", "system.reset", "wifi.scan", "wifi.scan.get", "ota.start", "ota.sources.get", "ota.check", "ota.check.get", "ota.install", "schedules.get", "schedules.put", "schedules.enable", "schedules.delete", "time.get", "time.set"};
void ph_capabilities(ph_device *d,ph_writer *w) {
    identity(d,w);phw_text(w, "mqtt_protocol", "openiot");phw_u32(w, "mqtt_protocol_version", 2);
    phw_begin(w, "actions", true);
    for (unsigned i = 0; i < sizeof(actions)/sizeof(*actions); ++i) phw_text(w, NULL, actions[i]);
    phw_end(w); phw_u32(w, "outlet_count", 1); phw_u32(w, "udp_port", 11288);
    phw_begin(w,"power_on_modes",true);phw_text(w,NULL,"off");phw_text(w,NULL,"on");phw_text(w,NULL,"restore");phw_end(w);
    phw_begin(w,"schedule_triggers",true);phw_text(w,NULL,"weekly");phw_text(w,NULL,"once");phw_text(w,NULL,"power");phw_end(w);
    phw_u32(w,"power_schedule_capacity",PH_POWER_RULES_MAX);phw_u32(w,"schedule_capacity",PH_POWER_RULES_MAX+PH_TIME_RULES_MAX);
    phw_bool(w, "local_auth", true); phw_bool(w, "power_metering_supported", true);
    phw_bool(w, "last_power_sample", true);
    phw_text(w,"metering_chip","HLW8032");
    phw_bool(w,"ota_upload",false); phw_bool(w,"config_backup",false); phw_bool(w,"config_recovery",false);
    phw_u32(w,"mqtt_password_max",127);phw_u32(w,"name_max_bytes",sizeof(d->settings.name)-1);
    phw_u32(w,"ota_url_max",127);phw_bool(w,"wifi_trial",false);
    phw_begin(w,"status_views",true);phw_text(w,NULL,"full");phw_text(w,NULL,"live");phw_end(w);
}
static void config(ph_device *d, ph_writer *w) {
    ph_status(d,w);
}
size_t ph_query(ph_device *d, const char *action, ph_wire_format f, void *out, size_t n) {
    ph_writer w; struct printbuf b;
    if (!ph_binary_format(f) || !phw_init_fixed(&w, f, &b, out, n)) return 0;
    phw_begin(&w, NULL, false);
    if (!strcmp(action, "status.get")) ph_status(d, &w);
    else if (!strcmp(action, "info.get")) identity(d, &w);
    else if (!strcmp(action, "capabilities.get")) ph_capabilities(d,&w);
    else if (!strcmp(action, "diagnostics.get")) ph_diagnostics(d,&w);
    else if (!strcmp(action, "config.get")) config(d, &w);
    else return 0;
    phw_end(&w); return phw_finish_fixed(&w);
}
static bool text_field(const ph_value *v, const char *k, char *out, size_t n) {
    ph_value t; return phv_get(v, k, &t) && phv_text(&t, out, n);
}
static bool boolean(const ph_value *v, const char *k, bool *out) {
    ph_value t; return phv_get(v, k, &t) && phv_bool(&t, out);
}
static bool identifier(const char *s) {
    if (!*s) return false;
    for (; *s; s++) if (!((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') || (*s >= '0' && *s <= '9') || *s == '_' || *s == '-' || *s == '.')) return false;
    return true;
}
/* Sort nested parameter maps so equivalent retry
 * requests compare identically across map order and binary formats. */
static size_t canonical_params(const ph_value *p, void *out, size_t size) {
    ph_writer w;struct printbuf b;char previous[128]="";
    phw_init_fixed(&w,PH_WIRE_MSGPACK,&b,out,size);phw_begin(&w,NULL,false);
    for(unsigned i=0;i<p->count;++i){
        ph_iterator it;ph_value v,chosen;char key[128],best[128]="";bool found=false;
        if(!phv_iter(p,&it))return 0;
        while(phv_next(&it,key,&v))if((!i||strcmp(key,previous)>0)&&(!found||strcmp(key,best)<0)){strcpy(best,key);chosen=v;found=true;}
        if(!found)return 0;
        phw_value_canonical(&w,best,&chosen);strcpy(previous,best);
    }
    phw_end(&w);return phw_finish_fixed(&w);
}
static bool integer(const ph_value *p,const char *key,int64_t *out,int64_t lo,int64_t hi){
    ph_value v;return phv_get(p,key,&v)&&phv_int(&v,out)&&*out>=lo&&*out<=hi;
}
static bool persist(ph_device *d,ph_settings *next){
    if(next->revision==INT32_MAX)return false;
    ++next->revision;next->energy_kwh=d->meter.energy_kwh;
    if(next->power_on==PH_BOOT_RESTORE)next->last_relay=d->relay;
    if(!d->ops.save(d->ops.user,next))return false;
    d->settings=*next;++d->sequence;return true;
}
/* This direct business path is shared by transport commands and local rules. */
static __attribute__((noinline)) const char *outlet_set(ph_device *d,bool on){
    if(d->local_hold&&(uint32_t)(d->ops.now(d->ops.user)-d->local_at)<1500u)return "busy";
    if(d->relay==on)return "accepted";
    if(d->settings.power_on==PH_BOOT_RESTORE){
        ph_settings next=d->settings;next.last_relay=on;next.energy_kwh=d->meter.energy_kwh;
        if(!d->ops.save(d->ops.user,&next))return "storage_error";
        d->settings=next;
    }
    d->relay=on;
    d->meter.fields &= ~PH_METER_POWER_FIELD;
    ++d->sequence;d->ops.relay(d->ops.user,on);return "accepted";
}
static void power_rule_fields(ph_device *d,unsigned slot,ph_writer *w){
    const ph_power_rule *r=&d->settings.power_rules[slot];
    phw_u32(w,"id",r->id);phw_bool(w,"enabled",r->enabled);phw_text(w,"trigger","power");
    phw_text(w,"comparison",r->comparison==PH_POWER_ABOVE?"above":"below");
    phw_u32(w,"power_milliwatts",r->power_milliwatts);phw_u32(w,"seconds",r->seconds);
    phw_text(w,"state",d->power_triggers[slot].fired?"executed":"waiting");
    phw_text(w,"action","outlet.set");phw_begin(w,"params",false);
    phw_bool(w,"on",r->on);if(r->target!=255)phw_u32(w,"index",r->target);phw_end(w);
}
static const char *time_action_name(unsigned kind){
    return kind==PH_AUTO_OUTLET?"outlet.set":kind==PH_AUTO_CHILD_LOCK?"child_lock.set":kind==PH_AUTO_INDICATOR?"indicator.set":"system.reboot";
}
static void time_rule_fields(const ph_schedule_task *t,ph_writer *w){
    phw_u32(w,"id",t->id);phw_bool(w,"enabled",t->enabled);phw_text(w,"trigger",t->once?"once":"weekly");
    phw_u32(w,"days",t->days);phw_u32(w,"minute",t->minute);phw_u32(w,"at",t->at);phw_u32(w,"last",t->last);
    static const char *states[]={"waiting","executed","missed","busy"};phw_text(w,"state",states[t->state]);
    phw_text(w,"action",time_action_name(t->action.kind));phw_begin(w,"params",false);
    if(t->action.kind==PH_AUTO_OUTLET){phw_bool(w,"on",t->action.value);if(t->action.target!=255)phw_u32(w,"index",t->action.target);}
    else if(t->action.kind!=PH_AUTO_REBOOT)phw_bool(w,"enabled",t->action.value);phw_end(w);
}
static bool parse_time_rule(const ph_value *p,ph_schedule_task *t){
    ph_value v,params;int64_t n;bool value;
    memset(t,0,sizeof(*t));
    if(!phv_get(p,"trigger",&v))return false;
    if(phv_equal_text(&v,"once")){
        t->once=1;if(!phv_keys(p,"|id||enabled||trigger||at||action||params|")||!integer(p,"at",&n,1577836800,INT32_MAX))return false;t->at=n;
    }else if(phv_equal_text(&v,"weekly")){
        if(!phv_keys(p,"|id||enabled||trigger||days||minute||action||params|")||!integer(p,"days",&n,1,127))return false;t->days=n;
        if(!integer(p,"minute",&n,0,1439))return false;t->minute=n;
    }else return false;
    if(!boolean(p,"enabled",&value))return false;t->enabled=value;
    if(!phv_get(p,"action",&v)||!phv_get(p,"params",&params)||params.kind!=PHV_MAP)return false;
    if(phv_equal_text(&v,"outlet.set")){
        t->action.kind=PH_AUTO_OUTLET;t->action.target=255;
        if(!phv_keys(&params,"|on||index|")||!boolean(&params,"on",&value))return false;t->action.value=value;
        if(phv_get(&params,"index",&v)){if(!integer(&params,"index",&n,0,0))return false;t->action.target=0;}
    }else if(phv_equal_text(&v,"indicator.set")||phv_equal_text(&v,"child_lock.set")){
        t->action.kind=phv_equal_text(&v,"indicator.set")?PH_AUTO_INDICATOR:PH_AUTO_CHILD_LOCK;
        if(!phv_keys(&params,"|enabled|")||!boolean(&params,"enabled",&value))return false;t->action.value=value;
    }else if(phv_equal_text(&v,"system.reboot")){t->action.kind=PH_AUTO_REBOOT;if(params.count)return false;}
    else return false;
    return time_rule_valid(t);
}
static bool rule_id_used(const ph_settings *s,unsigned id){
    for(unsigned i=0;i<PH_POWER_RULES_MAX;i++)if(s->power_rules[i].id==id)return true;
    for(unsigned i=0;i<PH_TIME_RULES_MAX;i++)if(s->time_rules[i].id==id)return true;return false;
}
static __attribute__((noinline)) const char *schedules(ph_device *d,const char *action,const ph_value *p,ph_writer *w){
    int64_t id=0,n;ph_value v;bool enabled=false;
    if(!strcmp(action,"schedules.get")){
        int64_t offset=0,limit=8;
        if(!phv_keys(p,"|offset||limit|")||(phv_get(p,"offset",&v)&&!integer(p,"offset",&offset,0,PH_POWER_RULES_MAX+PH_TIME_RULES_MAX))||
           (phv_get(p,"limit",&v)&&!integer(p,"limit",&limit,1,8)))return "invalid_params";
        unsigned count=0,emitted=0;phw_begin(w,"items",true);
        for(unsigned i=0;i<PH_POWER_RULES_MAX+PH_TIME_RULES_MAX;i++){
            bool power=i<PH_POWER_RULES_MAX;unsigned slot=power?i:i-PH_POWER_RULES_MAX;
            if(!(power?d->settings.power_rules[slot].id:d->settings.time_rules[slot].id))continue;
            if(count++<(unsigned)offset||!limit)continue;
            phw_begin(w,NULL,false);if(power)power_rule_fields(d,slot,w);else time_rule_fields(&d->settings.time_rules[slot],w);phw_end(w);--limit;++emitted;
        }
        phw_end(w);phw_u32(w,"next",(unsigned)offset+emitted);phw_u32(w,"count",count);phw_u32(w,"capacity",PH_POWER_RULES_MAX+PH_TIME_RULES_MAX);return "ok";
    }
    if(phv_get(p,"id",&v)&&!integer(p,"id",&id,1,65535))return "invalid_params";
    ph_settings next=d->settings;int power_slot=-1,time_slot=-1;
    for(unsigned i=0;i<PH_POWER_RULES_MAX;i++)if(id&&next.power_rules[i].id==id)power_slot=i;
    for(unsigned i=0;i<PH_TIME_RULES_MAX;i++)if(id&&next.time_rules[i].id==id)time_slot=i;
    if(id&&power_slot<0&&time_slot<0)return "not_found";
    bool put=!strcmp(action,"schedules.put"),power=false;
    if(put){
        if(!phv_get(p,"trigger",&v))return "invalid_params";power=phv_equal_text(&v,"power");
        ph_power_rule r;ph_schedule_task t;
        if(power){
            memset(&r,0,sizeof(r));r.target=255;
            if(!phv_keys(p,"|id||enabled||trigger||comparison||power_milliwatts||seconds||action||params|")||!boolean(p,"enabled",&enabled))return "invalid_params";r.enabled=enabled;
            if(!phv_get(p,"comparison",&v))return "invalid_params";
            if(phv_equal_text(&v,"above"))r.comparison=PH_POWER_ABOVE;else if(phv_equal_text(&v,"below"))r.comparison=PH_POWER_BELOW;else return "invalid_params";
            if(!integer(p,"power_milliwatts",&n,0,PH_POWER_LIMIT_MW))return "invalid_params";r.power_milliwatts=n;
            if(!integer(p,"seconds",&n,0,PH_POWER_DURATION_MAX))return "invalid_params";r.seconds=n;
            if(!phv_get(p,"action",&v)||!phv_equal_text(&v,"outlet.set")||!phv_get(p,"params",&v)||v.kind!=PHV_MAP||!phv_keys(&v,"|index||on|")||!boolean(&v,"on",&enabled))return "invalid_params";r.on=enabled;
            ph_value index;if(phv_get(&v,"index",&index)){if(!integer(&v,"index",&n,0,0))return "invalid_params";r.target=0;}
            if(power_slot<0)for(unsigned i=0;i<PH_POWER_RULES_MAX;i++)if(!next.power_rules[i].id){power_slot=i;break;}
            if(power_slot<0)return "capacity";
        }else{
            if(!parse_time_rule(p,&t))return "invalid_params";
            if(time_slot<0)for(unsigned i=0;i<PH_TIME_RULES_MAX;i++)if(!next.time_rules[i].id){time_slot=i;break;}
            if(time_slot<0)return "capacity";
        }
        if(!id){do{id=next.power_next_id++;if(!next.power_next_id)next.power_next_id=1;}while(rule_id_used(&next,id));}
        if(power){r.id=id;next.power_rules[power_slot]=r;if(time_slot>=0)memset(&next.time_rules[time_slot],0,sizeof(t));}
        else{t.id=id;next.time_rules[time_slot]=t;if(power_slot>=0)memset(&next.power_rules[power_slot],0,sizeof(r));}
    }else if(!strcmp(action,"schedules.enable")||!strcmp(action,"schedules.delete")){
        bool enable=!strcmp(action,"schedules.enable");
        if(!id||!phv_keys(p,enable?"|id||enabled|":"|id|")||(enable&&!boolean(p,"enabled",&enabled)))return "invalid_params";
        if(power_slot>=0){if(enable)next.power_rules[power_slot].enabled=enabled;else memset(&next.power_rules[power_slot],0,sizeof(ph_power_rule));}
        else if(time_slot>=0){if(enable){next.time_rules[time_slot].enabled=enabled;next.time_rules[time_slot].state=0;}else memset(&next.time_rules[time_slot],0,sizeof(ph_schedule_task));}
        else return "not_found";
    }else return "unsupported";
    if(!persist(d,&next))return "storage_error";
    if(power_slot>=0)memset(&d->power_triggers[power_slot],0,sizeof(ph_power_trigger));
    if(put){if(power)power_rule_fields(d,power_slot,w);else time_rule_fields(&d->settings.time_rules[time_slot],w);}
    return "accepted";
}
static __attribute__((noinline)) const char *clock_set(ph_device *d,const ph_value *p,ph_writer *w){
    ph_settings next=d->settings;int64_t zone;ph_value v;
    if(!phv_keys(p,"|timezone_minutes||ntp_host|")||!integer(p,"timezone_minutes",&zone,-720,840))return "invalid_params";
    next.timezone=zone;
    if(phv_get(p,"ntp_host",&v)&&(!text_field(p,"ntp_host",next.ntp_host,sizeof(next.ntp_host))||!ntp_host_valid(next.ntp_host)))return "invalid_params";
    if(!persist(d,&next))return "storage_error";clock_fields(d,w);return "accepted";
}
/* Wall schedules commit before execution, including reboot, just as TC1 does. */
void ph_schedule_poll(ph_device *d){
    uint32_t now=ph_clock_utc(d),ms=d->ops.now(d->ops.user);
    if(d->maintenance||!d->clock_valid){d->clock_armed=false;return;}
    if(!d->clock_armed||ph_schedule_jump(now,d->clock_previous,ms,d->clock_previous_ms)){
        d->clock_previous=now;d->clock_previous_ms=ms;if(now>d->clock_highwater)d->clock_highwater=now;d->clock_armed=true;return;
    }
    d->clock_previous_ms=ms;if(now<=d->clock_previous){d->clock_previous=now;return;}
    for(unsigned pass=0;pass<2;pass++){
        unsigned last_id=0;
        for(unsigned count=0;count<PH_TIME_RULES_MAX;count++){
            int slot=-1;unsigned id=65536;uint32_t occurrence=0;
            for(unsigned i=0;i<PH_TIME_RULES_MAX;i++){
                const ph_schedule_task *t=&d->settings.time_rules[i];uint32_t at=ph_schedule_at(t,now,d->settings.timezone);
                if(t->id<=last_id||t->id>=id||((t->action.kind==PH_AUTO_REBOOT)!=(pass==1))||!ph_schedule_due(t,at,now,d->clock_previous,d->clock_highwater))continue;
                slot=i;id=t->id;occurrence=at;
            }
            if(slot<0)break;last_id=id;
            ph_settings next=d->settings;ph_schedule_task *t=&next.time_rules[slot];ph_schedule_action a=t->action;
            bool timely=ph_schedule_timely(occurrence,now,d->clock_highwater);t->last=occurrence;t->state=timely?1:2;if(t->once)t->enabled=0;
            if(!persist(d,&next))break;
            if(!timely)continue;
            const char *code="accepted";
            if(a.kind==PH_AUTO_OUTLET)code=outlet_set(d,a.value);
            else if(a.kind==PH_AUTO_REBOOT){if(d->ops.reboot)d->ops.reboot(d->ops.user);else code="unsupported";}
            else{next=d->settings;if(a.kind==PH_AUTO_INDICATOR)next.indicator=a.value;else next.child_lock=a.value;if(!persist(d,&next))code="storage_error";}
            if(strcmp(code,"accepted")){next=d->settings;next.time_rules[slot].state=3;(void)persist(d,&next);}
        }
    }
    d->clock_previous=now;if(now>d->clock_highwater)d->clock_highwater=now;
}
void ph_power_poll(ph_device *d){
    uint32_t now=d->ops.now(d->ops.user);
    if(d->power_polled&&(uint32_t)(now-d->power_polled_at)<1000u)return;
    bool continuous=!d->power_polled||(uint32_t)(now-d->power_polled_at)<3000u;
    d->power_polled=true;d->power_polled_at=now;
    bool valid=continuous&&!d->maintenance&&(ph_meter_fields(&d->meter,now)&4)!=0;
    uint32_t mw=valid?(uint32_t)(d->meter.value[2]*1000.0+0.5):0;
    for(unsigned i=0;i<PH_POWER_RULES_MAX;i++){
        const ph_power_rule *r=&d->settings.power_rules[i];
        if(r->id&&ph_power_trigger_due(&d->power_triggers[i],r,now,valid,mw)&&!strcmp(outlet_set(d,r->on),"accepted"))ph_power_trigger_commit(&d->power_triggers[i]);
    }
}
/* Keep the settings snapshot out of read-only and platform-action call
 * chains. In particular, password commits do not need a second auth store. */
static __attribute__((noinline)) const char *execute_settings(ph_device *d,const char *section,
                                                             const ph_value *values,ph_writer *w) {
    ph_settings next=d->settings;ph_value v;bool on;
    if (!strcmp(section, "indicator.set") || !strcmp(section, "child_lock.set")) {
        if (!phv_keys(values, "|enabled|") || !boolean(values, "enabled", &on)) return "invalid_params";
        if (!strcmp(section, "indicator.set")) next.indicator = on; else next.child_lock = on;
    } else {
        if(!strcmp(section,"device")||!strcmp(section,"name.set")) {
            if(!strcmp(section,"name.set")&&(!phv_keys(values,"|name|")||!phv_get(values,"name",&v)||v.kind!=PHV_TEXT||!v.size))return "invalid_params";
            if(!values->count || !phv_keys(values,"|name||power_on||power_on_mode|"))return "invalid_params";
            if(phv_get(values,"name",&v)) {
                if(!phv_text(&v,next.name,sizeof(next.name)))return "invalid_params";
                if(!*next.name)strcpy(next.name,"S30M-V1B");
            }
            if(phv_get(values,"power_on",&v)){if(!phv_bool(&v,&on))return "invalid_params";next.power_on=on;}
            if(phv_get(values,"power_on_mode",&v)) {
                ph_value old;if(phv_get(values,"power_on",&old))return "invalid_params";
                if(phv_equal_text(&v,"off"))next.power_on=PH_BOOT_OFF;
                else if(phv_equal_text(&v,"on"))next.power_on=PH_BOOT_ON;
                else if(phv_equal_text(&v,"restore"))next.power_on=PH_BOOT_RESTORE;else return "invalid_params";
            }
        } else if(!strcmp(section,"socket")) {
            int64_t index;
            if(values->count!=2 || !phv_keys(values,"|index||name|") ||
                !phv_get(values,"index",&v)||!phv_int(&v,&index)||index!=0 ||
                !text_field(values,"name",next.socket_name,sizeof(next.socket_name))||!*next.socket_name)return "invalid_params";
        } else if(!strcmp(section,"report")) {
            int64_t seconds;
            if(values->count!=1||!phv_get(values,"seconds",&v)||!phv_int(&v,&seconds)||seconds<1||seconds>3600)return "invalid_params";
            next.report_seconds=(uint32_t)seconds;
        } else if(!strcmp(section,"meter")) {
            const char *coeff[]={"voltage_coefficient","current_coefficient","power_coefficient"};
            if(!values->count||!phv_keys(values,"|voltage_coefficient||current_coefficient||power_coefficient|"))return "invalid_params";
            for(unsigned i=0;i<3;++i)if(phv_get(values,coeff[i],&v)) {
                double c;if(!phv_number(&v,&c)||!isfinite(c)||c<0.001||c>100)return "invalid_params";
                next.coefficients[i]=c;next.calibrated=1;
            }
        } else return "unsupported";
    }
    if (next.revision == INT32_MAX) return "busy";
    ++next.revision;
    next.energy_kwh=d->meter.energy_kwh;
    if(next.power_on==PH_BOOT_RESTORE)next.last_relay=d->relay;
    if (!d->ops.save(d->ops.user, &next)) return "storage_error";
    d->settings = next;
    /* Recompute fresh samples immediately when calibration changes. */
    for(unsigned i=0;i<3;++i){d->meter.value[i]=d->meter.raw[i]*next.coefficients[i];if(d->meter.value[i]>(i==0?500:i==1?100:25000))d->meter.fields&=~(1u<<i);}
    ++d->sequence; phw_u32(w,"revision",next.revision);
    if(!strcmp(section,"name.set"))phw_text(w,"name",next.name);
    return "accepted";
}
static const char *execute(ph_device *d, const char *action, const ph_value *p, ph_writer *w, bool admin,bool control) {
    bool on; ph_value v;
    if (!strcmp(action, "status.get")) {
        if (!phv_keys(p, "|view|")) return "invalid_params";
        if (phv_get(p, "view", &v) && !phv_equal_text(&v, "full") && !phv_equal_text(&v, "live")) return "invalid_params";
        ph_status(d, w); return "ok";
    }
    if (!strcmp(action, "capabilities.get") || !strcmp(action,"diagnostics.get") || !strcmp(action, "info.get") || !strcmp(action, "config.get") || !strcmp(action, "power.get")) {
        if (p->count) return "invalid_params";
        if (!strcmp(action, "capabilities.get")) ph_capabilities(d,w);
        else if (!strcmp(action,"diagnostics.get")) ph_diagnostics(d,w);
        else if (!strcmp(action, "info.get")) identity(d, w);
        else if (!strcmp(action, "config.get")) config(d, w);
        else {
            uint32_t now = d->ops.now(d->ops.user);
            const ph_meter *meter = &d->meter;
            phw_bool(w,"on",d->relay);phw_bool(w,"metering_supported",true);
            if (ph_meter_fields(meter, now) & PH_METER_POWER_FIELD) {
                phw_number(w, "power_watts", meter->value[2]);
            } else {
                phw_null(w, "power_watts");
                uint32_t age = now - meter->field_at[2];
                if ((meter->fields & PH_METER_POWER_FIELD) && age < PH_METER_POWER_HOLD_MS &&
                    (uint32_t)(now - meter->frame_at) < PH_METER_FRESH_MS) {
                    phw_begin(w, "last_power_sample", false);
                    phw_number(w, "watts", meter->value[2]);
                    phw_u32(w, "age_ms", age);
                    phw_end(w);
                }
            }
            phw_number(w,"energy_kwh",meter->energy_kwh);
            ph_meter_write(meter,w,now,d->settings.calibrated);
        }
        return "ok";
    }
    if (!strcmp(action, "outlet.set")) {
        int64_t index;
        if (!phv_keys(p, "|index||on|") || !boolean(p, "on", &on) ||
            (phv_get(p, "index", &v) && (!phv_int(&v, &index) || index != 0))) return "invalid_params";
        const char *code=outlet_set(d,on);if(!strcmp(code,"accepted"))phw_bool(w,"on",on);return code;
    }
    if(!strcmp(action,"time.get")){if(p->count)return "invalid_params";clock_fields(d,w);return "ok";}
    if(!strcmp(action,"schedules.get"))return schedules(d,action,p,w);
    if (!strcmp(action,"wifi.scan.get"))return d->ops.platform_action?d->ops.platform_action(d->ops.user,action,p,w,admin):"unsupported";
    if (!admin && !(control&&(!strcmp(action,"indicator.set")||!strcmp(action,"child_lock.set")||!strcmp(action,"name.set")))) return "unauthorized";
    if(!strcmp(action,"time.set"))return clock_set(d,p,w);
    if(!strcmp(action,"name.set"))return execute_settings(d,action,p,w);
    if(!strncmp(action,"schedules.",10))return schedules(d,action,p,w);
    if (!strcmp(action, "system.reboot")) {
        if (p->count) return "invalid_params";
        if (!d->ops.reboot) return "unsupported";
        d->ops.reboot(d->ops.user); return "accepted";
    }
    if(!strcmp(action,"indicator.set")||!strcmp(action,"child_lock.set"))
        return execute_settings(d,action,p,w);
    if(!strcmp(action,"config.set")) {
        char section[24];ph_value values;
        if(p->count!=2||!phv_keys(p,"|section||values|")||
           !text_field(p,"section",section,sizeof(section))||!phv_get(p,"values",&values)||values.kind!=PHV_MAP)
            return "invalid_params";
        if(!strcmp(section,"device")||!strcmp(section,"socket")||!strcmp(section,"report")||!strcmp(section,"meter"))
            return execute_settings(d,section,&values,w);
    }
    return d->ops.platform_action?d->ops.platform_action(d->ops.user,action,p,w,admin):"unsupported";
}

/* Queries have no replay snapshot. Emit their data directly into the reserved
 * response, rather than retaining a second 4 KiB map on the MQTT owner stack.
 * Map member order is immaterial in both binary formats. */
static __attribute__((noinline)) size_t query_result(ph_device *d,const char *action,const ph_value *params,
                  const char *id,ph_wire_format output,bool admin,bool control,void *out,size_t capacity) {
    ph_writer w;struct printbuf b;
    phw_init_fixed(&w,output,&b,out,capacity);phw_begin(&w,NULL,false);
    if(identifier(id))phw_text(&w,"request_id",id);
    phw_begin(&w,"data",false);const char *code=execute(d,action,params,&w,admin,control);phw_end(&w);
    phw_text(&w,"code",code);phw_text(&w,"message",code);phw_end(&w);
    return phw_finish_fixed(&w);
}
static size_t command_response(const char *id,const char *code,const void *data,size_t data_n,
                               ph_wire_format output,void *out,size_t capacity) {
    ph_writer w;struct printbuf b;
    phw_init_fixed(&w,output,&b,out,capacity);phw_begin(&w,NULL,false);
    if(identifier(id))phw_text(&w,"request_id",id);
    phw_text(&w,"code",code);phw_text(&w,"message",code);
    phw_begin(&w,"data",false);if(data_n)phw_cached_fields(&w,data,data_n);phw_end(&w);
    phw_end(&w);return phw_finish_fixed(&w);
}
/* Fixed response storage and an eight-command idempotency window are reserved
 * before mutations. Canonical params catch conflicts across wire formats;
 * domains prevent a remote wire ID from colliding with a LAN session hash. */
static __attribute__((noinline)) size_t command_parsed(ph_device *d,const char *action,const ph_value *params,
                  const char *id,const char *receipt_key,uint8_t domain,ph_wire_format output,
                  bool authorized,bool admin,bool control,void *out,size_t capacity) {
    unsigned char data[sizeof(d->receipts[0].data)], canonical[512]; size_t data_n = 0, canonical_n = 0;
    ph_writer w; struct printbuf b; const char *code = "invalid_params";
    if (!authorized) { code = "unauthorized"; goto response; }
    canonical_n=canonical_params(params,canonical,sizeof(canonical));
    if (!canonical_n) goto response;
    size_t action_len=strlen(action);
    bool mutation = action_len<4 || strcmp(action+action_len-4,".get") != 0;
    if(!mutation)return query_result(d,action,params,id,output,admin,control,out,capacity);
    if (mutation && !identifier(id))goto response;
    if (mutation) for (unsigned i = 0; i < 8; ++i) {
        ph_receipt *r = &d->receipts[i]; if (r->domain!=domain||strcmp(receipt_key,r->id)) continue;
        if (strcmp(action, r->action) || canonical_n != r->params_len || memcmp(canonical, r->params, canonical_n)) { code = "conflict"; goto response; }
        code = r->code; memcpy(data, r->data, r->data_len); data_n = r->data_len; goto response;
    }
    if(mutation && d->maintenance){code="busy";goto response;}
    phw_init_fixed(&w, PH_WIRE_MSGPACK, &b, data, mutation ? sizeof(d->receipts[0].data) : sizeof(data)); phw_begin(&w, NULL, false);
    code = execute(d, action, params, &w, admin,control); phw_end(&w); data_n = phw_finish_fixed(&w);
    if (!data_n) return 0;
    if(mutation&&!strcmp(code,"accepted"))d->status_size=0;
    if (mutation && strcmp(code, "busy") && strcmp(code, "unauthorized")) {
        ph_receipt *r = &d->receipts[d->next_receipt++ % 8];
        strcpy(r->id,receipt_key);r->domain=domain;strcpy(r->action,action);memcpy(r->params,canonical,canonical_n);r->params_len=canonical_n;
        memcpy(r->data, data, data_n); r->data_len = data_n; r->code = code;
    }
response:
    return command_response(id,code,data,data_n,output,out,capacity);
}
size_t ph_command(ph_device *d,const void *bytes,size_t n,ph_wire_format input,
                  ph_wire_format output,bool authorized,bool admin,void *out,size_t capacity) {
    ph_value root,params;char id[65]="",action[40]="";
    if(!ph_binary_format(input)||!ph_binary_format(output)||capacity<PH_OUTPUT_MAX||n>PH_INPUT_MAX)return 0;
    if(!phv_parse(input,bytes,n,&root)||root.kind!=PHV_MAP||
       !phv_keys(&root,"|request_id||action||params|")||
       (phv_get(&root,"request_id",&params)&&(!text_field(&root,"request_id",id,sizeof(id))||!identifier(id)))||
       !text_field(&root,"action",action,sizeof(action))||!phv_get(&root,"params",&params)||params.kind!=PHV_MAP)
        return command_response(id,"invalid_params",NULL,0,output,out,capacity);
    return command_parsed(d,action,&params,id,id,0,output,authorized,admin,false,out,capacity);
}
size_t ph_command_context(ph_device *d,const char *action,const ph_value *params,
                          const char *id,const char *receipt_key,const ph_auth_context *context,
                          ph_wire_format output,void *out,size_t capacity,bool *admitted) {
    static const char *const allowed[]={"status.get","info.get","capabilities.get","diagnostics.get",
                                       "power.get","outlet.set","indicator.set","child_lock.set","name.set"};
    if(admitted)*admitted=false;
    if(!d||!admitted||!action||!params||!id||!receipt_key||!out||
       !ph_binary_format(output)||capacity<PH_OUTPUT_MAX)return 0;
    if(!context||(context->source!=PH_AUTH_UDP_PAIR&&context->source!=PH_AUTH_UDP_MQTT))return 0;
    bool control=ph_auth_context_valid(context,PH_AUTH_SCOPE_CONTROL);
    if(!control&&!ph_auth_context_valid(context,PH_AUTH_SCOPE_SENSOR))return 0;
    *admitted=true;
    if(strlen(id)>64||!identifier(id)||strlen(action)>=sizeof(d->receipts[0].action)||
       strlen(receipt_key)!=64||!identifier(receipt_key)||params->kind!=PHV_MAP)
        return command_response(id,"invalid_params",NULL,0,output,out,capacity);
    bool supported=false;for(unsigned i=0;i<sizeof(allowed)/sizeof(*allowed);++i)if(!strcmp(action,allowed[i]))supported=true;
    if(!supported)return command_response(id,"unsupported",NULL,0,output,out,capacity);
    size_t length=strlen(action);
    if(!control&&(length<4||strcmp(action+length-4,".get")))
        return command_response(id,"unauthorized",NULL,0,output,out,capacity);
    return command_parsed(d,action,params,id,receipt_key,1,output,true,false,control,out,capacity);
}
bool ph_local_toggle(ph_device *d) {
    if (d->settings.child_lock || d->maintenance) return false;
    d->relay = !d->relay; d->local_at = d->ops.now(d->ops.user); d->local_hold = true;
    d->meter.fields &= ~PH_METER_POWER_FIELD;
    for(unsigned i=0;i<PH_POWER_RULES_MAX;i++)ph_power_trigger_override(&d->power_triggers[i]);
    ++d->sequence; d->ops.relay(d->ops.user, d->relay); return true;
}
