/* ET8PRO persistence setup from the existing GPL rc/ate.c.
 * Strong definitions replace only the weak donor helpers; all callers,
 * including cfe_nvram_safe_get_raw initialization, resolve to these.
 */
#include <stdlib.h>
#include <unistd.h>
#include "rc.h"

int start_envrams(void)
{
    if (pids("envrams"))
        return 0;
    system("mkdir -p /tmp/mnt/defaults");
    system("umount /tmp/mnt/defaults");
    system("mount -t ubifs ubi:defaults /tmp/mnt/defaults");
    system("/usr/sbin/envrams >/dev/null");
    sleep(1);
    system("sleep 1; umount /mnt/defaults; sleep 1");
    return 1;
}

void stop_envrams(void)
{
    killall_tk("envrams");
#ifdef RTCONFIG_USB
    system("umount /tmp/mnt/defaults &> /dev/null");
#else
    system("umount /mnt/defaults &> /dev/null");
#endif
}
