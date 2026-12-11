"""Peer edits must not reconnect the MQTT session that grants UDP access."""
from pathlib import Path
import subprocess, tempfile, unittest
ROOT=Path(__file__).resolve().parents[1]
class LinkageSubscriptionStability(unittest.TestCase):
 def test_peer_changes_keep_subscription_group_changes_do_not(self):
  source=(ROOT/'common/runtime.c').read_text()
  pre=r'''
#include <assert.h>
#include "common/phicomm_features.h"
#define FEATURE_DEVICE_A1
#define LOCAL_ID "aabbccddeeff"
static feature_config_t config;
static mqtt_account_t mqtt_snapshot(void){
    mqtt_account_t a;assert(mqtt_account_init(&a,MQTT_TOPIC_TMCP,"a1","tester",LOCAL_ID));return a;
}
static void a1_feature_group_get(char *out){memcpy(out,config.group,sizeof(config.group));}
'''
  code=pre+'\n'+source[source.index('#ifdef FEATURE_DEVICE_A1\n#define FEATURE_MQTT_FILTER_COUNT'):source.index('static bool virtual_input(')]+r'''
int main(void){char f[3][FEATURE_TOPIC_MAX];assert(feature_mqtt_filters(f,3)==3);
for(unsigned peers=0;peers<=4;peers++){config.peer_count=peers;assert(feature_mqtt_filters_current(f,3));}
config.peer_count=0;assert(feature_mqtt_filters_current(f,3));strcpy(config.group,"other-group");assert(!feature_mqtt_filters_current(f,3));
assert(feature_mqtt_filters(f,3)==3&&feature_mqtt_filters_current(f,3));char before[sizeof(f)];memcpy(before,f,sizeof(f));assert(feature_mqtt_filters(f,2)==FEATURE_MQTT_FILTER_ERROR&&!memcmp(before,f,sizeof(f)));return 0;}
'''
  with tempfile.TemporaryDirectory() as d:
   p=Path(d);(p/'test.c').write_text(code)
   subprocess.run(['cc','-std=c99','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer','-no-pie','-I'+str(ROOT),'-I'+str(ROOT/'tests/host'),str(p/'test.c'),'-o',str(p/'test')],check=True)
   subprocess.run([str(p/'test')],check=True)
