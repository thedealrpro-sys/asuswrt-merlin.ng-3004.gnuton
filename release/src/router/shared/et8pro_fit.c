/* Bounded ET8PRO FIT compatibility validation. No substring scans or bypasses.
 * The outer bundle chooses bootfs; its inner FIT must explicitly select the
 * running board's device tree. Full image verification remains in imgutil.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "et8pro_fit.h"

struct fit {
    const unsigned char *data;
    size_t total, begin, end, strings, strings_size;
};

static uint32_t be32(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

static int range(size_t start, size_t size, size_t bound)
{
    return start <= bound && size <= bound - start;
}

static int fit_open(struct fit *f, const unsigned char *data, size_t available)
{
    size_t structure_size, reservation, reservation_end;
    if (!data || available < 40 || be32(data) != UINT32_C(0xd00dfeed))
        return -1;
    f->data = data;
    f->total = be32(data + 4);
    f->begin = be32(data + 8);
    f->strings = be32(data + 12);
    f->strings_size = be32(data + 32);
    structure_size = be32(data + 36);
    if (f->total < 40 || f->total > available || be32(data + 20) < 17 ||
        be32(data + 24) > 17 || f->begin < 40 || (f->begin & 3) ||
        f->strings < 40 || !range(f->begin, structure_size, f->total) ||
        !range(f->strings, f->strings_size, f->total))
        return -1;
    f->end = f->begin + structure_size;
    if (f->begin < f->strings + f->strings_size && f->strings < f->end)
        return -1;
    reservation = be32(data + 16);
    if (reservation < 40 || (reservation & 7)) return -1;
    reservation_end = reservation;
    for (;;) {
        int terminator;
        if (!range(reservation_end, 16, f->total)) return -1;
        terminator = !be32(data + reservation_end) && !be32(data + reservation_end + 4) &&
                     !be32(data + reservation_end + 8) && !be32(data + reservation_end + 12);
        reservation_end += 16;
        if (terminator) break;
    }
    if ((reservation < f->end && f->begin < reservation_end) ||
        (reservation < f->strings + f->strings_size && f->strings < reservation_end)) return -1;
    return 0;
}

/* Parse the complete structure even after finding a property. Reject duplicate
 * matching properties, broken nesting, missing terminators and all overruns.
 */
static int property(const struct fit *f, const char *wanted_path, const char *wanted_name,
                    const unsigned char **value, size_t *length)
{
    size_t p = f->begin, depth = 0, path_len = 0, previous[16];
    char path[512] = "";
    size_t names[512], parents[512], node_at_depth[16], node_count = 0;
    unsigned char children_seen[16] = {0};
    int root_seen = 0, found = 0;
    while (range(p, 4, f->end)) {
        uint32_t token = be32(f->data + p);
        p += 4;
        if (token == 1) {
            const unsigned char *nul;
            size_t name_len, padded;
            if (depth == 16 || (!depth && root_seen)) return -1;
            nul = memchr(f->data + p, 0, f->end - p);
            if (!nul) return -1;
            name_len = (size_t)(nul - (f->data + p));
            if ((!depth && name_len) || (depth && (!name_len || memchr(f->data + p, '/', name_len)))) return -1;
            padded = (name_len + 1 + 3) & ~(size_t)3;
            if (!range(p, padded, f->end)) return -1;
            {
                size_t parent = depth ? node_at_depth[depth - 1] : SIZE_MAX, i;
                if (node_count == 512) return -1;
                for (i = 0; i < node_count; i++)
                    if (parents[i] == parent && !strcmp((const char *)f->data + names[i], (const char *)f->data + p))
                        return -1;
                parents[node_count] = parent; names[node_count] = p;
                node_at_depth[depth] = node_count++;
                if (depth) children_seen[depth - 1] = 1;
                children_seen[depth] = 0;
            }
            previous[depth] = path_len;
            if (!depth) {
                path[0] = '/'; path_len = 1; root_seen = 1;
            } else {
                size_t separator = path_len > 1;
                if (name_len >= sizeof(path) - path_len - separator) return -1;
                if (separator) path[path_len++] = '/';
                memcpy(path + path_len, f->data + p, name_len);
                path_len += name_len;
            }
            path[path_len] = 0;
            depth++; p += padded;
        } else if (token == 2) {
            if (!depth) return -1;
            path_len = previous[--depth]; path[path_len] = 0;
        } else if (token == 3) {
            size_t size, name_offset, padded;
            const char *name;
            if (!depth || children_seen[depth - 1] || !range(p, 8, f->end)) return -1;
            size = be32(f->data + p); name_offset = be32(f->data + p + 4); p += 8;
            if (name_offset >= f->strings_size || !range(p, size, f->end)) return -1;
            name = (const char *)f->data + f->strings + name_offset;
            if (!memchr(name, 0, f->strings_size - name_offset)) return -1;
            if (!strcmp(path, wanted_path) && !strcmp(name, wanted_name)) {
                if (found) return -1;
                *value = f->data + p; *length = size; found = 1;
            }
            if (size > f->end - p || f->end - p - size < ((4 - (size & 3)) & 3)) return -1;
            padded = size + ((4 - (size & 3)) & 3); p += padded;
        } else if (token == 4) {
            continue;
        } else if (token == 9) {
            return root_seen && !depth ? found : -1;
        } else return -1;
    }
    return -1;
}

static int text(const struct fit *f, const char *path, const char *name, char *out, size_t capacity)
{
    const unsigned char *value;
    size_t length;
    if (property(f, path, name, &value, &length) != 1 || !length ||
        length > capacity || value[length - 1] || memchr(value, 0, length - 1))
        return -1;
    memcpy(out, value, length);
    return 0;
}

static int number(const struct fit *f, const char *path, const char *name, size_t *out)
{
    const unsigned char *value;
    size_t length;
    int result = property(f, path, name, &value, &length);
    if (result != 1) return result ? -1 : 0;
    if (length != 4) return -1;
    *out = be32(value);
    return 1;
}

static int external_image(const struct fit *f, const char *path, size_t containing_size,
                          size_t *position, size_t *size)
{
    size_t absolute = 0, relative = 0, base;
    int a, b;
    if (number(f, path, "data-size", size) != 1 || *size < 40) return -1;
    a = number(f, path, "data-position", &absolute);
    b = number(f, path, "data-offset", &relative);
    if (a < 0 || b < 0 || (a == 1) == (b == 1)) return -1;
    if (a == 1) *position = absolute;
    else {
        if (f->total > SIZE_MAX - 3) return -1;
        base = (f->total + 3) & ~(size_t)3;
        if (relative > SIZE_MAX - base) return -1;
        *position = base + relative;
    }
    return *position >= f->total && range(*position, *size, containing_size) ? 0 : -1;
}

int et8pro_check_pkgtb_boardid(const void *prefix, size_t prefix_size, const char *boardid)
{
    struct fit outer, inner;
    char description[64], configuration[96], image[96], path[256], expected[96], type[32];
    size_t boot_position, boot_size, available, dtb_position, dtb_size;
    const unsigned char *data = prefix;
    if (!boardid || (strcmp(boardid, "ET8PRO") && strcmp(boardid, "ET8PRO_GPY211"))) return -1;
    if (fit_open(&outer, data, prefix_size) || text(&outer, "/", "description", description, sizeof(description)) ||
        (strcmp(description, "ET8PRO") && strcmp(description, "ET8PRO_sec")) || text(&outer, "/configurations", "default", configuration, sizeof(configuration))) return -1;
    if (strchr(configuration, '/')) return -1;
    snprintf(path, sizeof(path), "/configurations/%s", configuration);
    if (text(&outer, path, "bootfs", image, sizeof(image)) || strchr(image, '/')) return -1;
    snprintf(path, sizeof(path), "/images/%s", image);
    /* Full bootfs may not have arrived yet. Its declared size is checked again
     * by imgutil; only its FIT header is read by this streaming preflight.
     */
    if (external_image(&outer, path, SIZE_MAX, &boot_position, &boot_size) ||
        !range(boot_position, 40, prefix_size)) return -1;
    available = prefix_size - boot_position;
    if (available > boot_size) available = boot_size;
    if (fit_open(&inner, data + boot_position, available)) return -1;
    snprintf(path, sizeof(path), "/configurations/conf_lx_%s", boardid);
    snprintf(expected, sizeof(expected), "fdt_%s", boardid);
    if (text(&inner, path, "fdt", image, sizeof(image)) || strcmp(image, expected)) return -1;
    snprintf(path, sizeof(path), "/images/%s", image);
    if (text(&inner, path, "type", type, sizeof(type)) || strcmp(type, "flat_dt") ||
        external_image(&inner, path, boot_size, &dtb_position, &dtb_size)) return -1;
    return !strcmp(description, "ET8PRO_sec") ? 2 : 1;
}
