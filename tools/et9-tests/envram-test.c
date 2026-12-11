#include <assert.h>
#include <stdio.h>
#include <string.h>
static char calls[1024]; static int running;
static void rec(const char*s){strcat(calls,s);strcat(calls,";");}
int pids(const char*s){assert(strcmp(s,"envrams")==0);return running;}
void killall_tk(const char*s){assert(strcmp(s,"envrams")==0);rec("kill");}
int fake_system(const char*s){rec(s);return 0;}
unsigned int fake_sleep(unsigned int n){assert(n==1);rec("wait");return 0;}
int start_envrams(void);void stop_envrams(void);
int main(void){
 running=1;assert(start_envrams()==0);assert(!calls[0]);
 running=0;assert(start_envrams()==1);
 assert(strcmp(calls,"mkdir -p /tmp/mnt/defaults;umount /tmp/mnt/defaults;mount -t ubifs ubi:defaults /tmp/mnt/defaults;/usr/sbin/envrams >/dev/null;wait;sleep 1; umount /mnt/defaults; sleep 1;")==0);
 calls[0]=0;stop_envrams();
#ifdef RTCONFIG_USB
 assert(strcmp(calls,"kill;umount /tmp/mnt/defaults &> /dev/null;")==0);
#else
 assert(strcmp(calls,"kill;umount /mnt/defaults &> /dev/null;")==0);
#endif
 puts("envram helper: existing daemon, defaults mount/wait order and cleanup passed");}
