#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
static const char *model, *threshold;
static char shared[256], calls[512];
static void record(const char *s) { strcat(calls,s); strcat(calls,";"); }
char *cfe_nvram_safe_get_raw(const char *key) {
    snprintf(shared,sizeof(shared),"%s",strcmp(key,"model")==0?model:threshold);
    return shared;
}
int start_envrams(void) { record("start"); return 0; }
int nvram_set(const char *key,const char *value) {
    assert(strcmp(key,"2:ed_thresh5g")==0); assert(strcmp(value,"-68")==0);
    record("nvram_set"); return 0;
}
int nvram_commit(void) { record("nvram_commit"); return 0; }
void fake_sync(void) { record("sync"); }
int cprintf(const char *format,...) { (void)format;return 0; }
int fake_system(const char *cmd) {
    if(strcmp(cmd,"envram set 2:ed_thresh5g=-68")==0) record("envram_set");
    else { assert(strcmp(cmd,"envram commit")==0);record("envram_commit"); }
    return 0;
}
void update_rf_para(void);
static void check(const char *m,const char *t,const char *want) {
    model=m;threshold=t;calls[0]=0;update_rf_para();assert(strcmp(calls,want)==0);
}
int main(void) {
    check("ZenWiFi_ET9","-62","");
    check("ET8PRO","-62","");
    check("ZenWiFi_ET8P","-68","");
    check("ZenWiFi_ET8P","-68extra","");
    check("ZenWiFi_ET8P","-62","start;nvram_set;envram_set;nvram_commit;envram_commit;sync;sync;sync;");
    check("ZenWiFi_ET8P","","start;nvram_set;envram_set;nvram_commit;envram_commit;sync;sync;sync;");
    puts("6 RF migration cases passed with mocked NVRAM, envram and sync; no device access");
}
