#ifndef ET8PRO_FIT_H
#define ET8PRO_FIT_H
#include <stddef.h>
/* Compatibility check only: integrity/signature validation remains in imgutil.
 * Returns 1 for an ordinary match, 2 for ET8PRO_sec, -1 on mismatch/malformed data.
 * prefix_size is the number of bytes actually received, not buffer capacity.
 */
int et8pro_check_pkgtb_boardid(const void *prefix, size_t prefix_size, const char *boardid);
#endif
