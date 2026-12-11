/* Compile-time contract for the selected ASUS RT-AXE7800 388_25206
 * libcfgmnt.so/cfg_server interfaces. Verified against ARM ELF field stores
 * at 716/720/724 and cfg_server shmget(KEY_SHM_CFG, 10752, ...).
 * A changed header/config/toolchain must stop the build, not corrupt SHM.
 */
#include <stddef.h>
#include <sys/types.h>
#include <shared.h>
#include "../cfg_mnt/cfg_lib.h"
#include "../cfg_mnt/cfg_slavelist_types.h"

_Static_assert(sizeof(time_t) == 4, "ET8PRO donor requires the SDK time32 ABI");
_Static_assert(sizeof(AVBL_CHANSPEC_T) == 728, "ET8PRO channel structure ABI mismatch");
_Static_assert(offsetof(AVBL_CHANSPEC_T, existTribandRe) == 716, "ET8PRO channel flags ABI mismatch");
_Static_assert(sizeof(CM_CLIENT_TABLE) == 10752, "ET8PRO mesh shared-memory ABI mismatch");
_Static_assert(offsetof(CM_CLIENT_TABLE, cost) == 10712, "ET8PRO mesh cost field ABI mismatch");
