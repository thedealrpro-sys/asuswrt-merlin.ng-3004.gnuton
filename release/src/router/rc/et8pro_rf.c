/* ET8PRO RF-parameter migration reconstructed from public ASUS ET9
 * 3.0.0.4.388_25307 rc, image SHA256 recorded in patch-provenance.json.
 * Stock ARM function 0xc5bf4..0xc5d00, called at 0x274b4 before the
 * ET8PRO lan_ifname initialization. This is a review candidate, not a
 * validated firmware port. Do not substitute another board's RF tables.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <bcmnvram.h>
#include "rc.h"

void update_rf_para(void)
{
    char model[255] = {0};

    snprintf(model, sizeof(model), "%s", cfe_nvram_safe_get_raw("model"));
    cprintf("rfpa update chk:needed: %d\n", 0);
    if (strcmp(model, "ZenWiFi_ET8P") != 0)
        return;
    if (strncmp(cfe_nvram_safe_get_raw("2:ed_thresh5g"), "-68", 3) == 0)
        return;

    start_envrams();
    nvram_set("2:ed_thresh5g", "-68");
    system("envram set 2:ed_thresh5g=-68");
    nvram_commit();
    system("envram commit");
    sync();
    sync();
    sync();
}
