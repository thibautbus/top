#include "ips.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TARGET_SIZE (8u * 1024u * 1024u)   /* as the loader's largest ROM */
#define HEADER 5u
#define RECORD 5u

static void set_error(char *error, size_t capacity, const char *message)
{
    if (error && capacity) snprintf(error, capacity, "%s", message);
}

int oracles_ips_is_patch(const uint8_t *data, size_t size) { return size >= HEADER && !memcmp(data, "PATCH", HEADER); }

static unsigned be(const uint8_t *p, unsigned bytes)
{
    unsigned v = 0;
    for (unsigned i = 0; i < bytes; i++) v = v << 8 | p[i];
    return v;
}

/* Walks the records: with `out` NULL, checks them and gives the target's size and the end of the last byte a record
 * writes, which may lie past the size the patch cuts the target to; else writes them into `out`. */
static int walk(const uint8_t *patch, size_t patch_size, size_t source_size, uint8_t *out, size_t *target_size, size_t *extent, char *error,
                size_t capacity)
{
    size_t at = HEADER, size = source_size, end = source_size;
    for (;;) {
        if (patch_size - at >= 3u && !memcmp(patch + at, "EOF", 3)) {
            const size_t left = patch_size - at - 3u;
            size = left == 3u ? be(patch + at + 3u, 3u) : end;
            if (left && left != 3u) { set_error(error, capacity, "the IPS patch has bytes past its end"); return -1; }
            break;
        }
        if (patch_size - at < RECORD) { set_error(error, capacity, "the IPS patch is cut short"); return -1; }
        const size_t offset = be(patch + at, 3u);
        size_t length = be(patch + at + 3u, 2u);
        const uint8_t *bytes = patch + at + RECORD;
        int run = 0;
        at += RECORD;
        if (!length) {
            if (patch_size - at < 3u) { set_error(error, capacity, "the IPS patch is cut short"); return -1; }
            length = be(patch + at, 2u);
            bytes = patch + at + 2u;
            run = 1;
            at += 3u;
            if (!length) { set_error(error, capacity, "the IPS patch has a run of no byte"); return -1; }
        } else {
            if (patch_size - at < length) { set_error(error, capacity, "the IPS patch is cut short"); return -1; }
            at += length;
        }
        if (offset + length > MAX_TARGET_SIZE) { set_error(error, capacity, "the IPS patch writes past the largest ROM"); return -1; }
        if (offset + length > end) end = offset + length;
        if (out) {
            if (run) memset(out + offset, bytes[0], length);
            else memcpy(out + offset, bytes, length);
        }
    }
    if (!size || size > MAX_TARGET_SIZE) { set_error(error, capacity, "the IPS patch makes an image of no size or past the largest ROM"); return -1; }
    *target_size = size;
    *extent = end;
    return 0;
}

uint8_t *oracles_ips_apply(const uint8_t *source, size_t source_size, const uint8_t *patch, size_t patch_size, size_t *target_size,
                           char *error, size_t error_capacity)
{
    if (!oracles_ips_is_patch(patch, patch_size)) { set_error(error, error_capacity, "not an IPS patch"); return NULL; }
    if (source_size > MAX_TARGET_SIZE) { set_error(error, error_capacity, "the ROM is larger than the largest ROM"); return NULL; }
    size_t size = 0, extent = 0;
    if (walk(patch, patch_size, source_size, NULL, &size, &extent, error, error_capacity) != 0) return NULL;
    /* Room for every record, the target cut after. */
    uint8_t *target = calloc(extent > size ? extent : size, 1);
    if (!target) { set_error(error, error_capacity, "out of memory"); return NULL; }
    memcpy(target, source, source_size);
    if (walk(patch, patch_size, source_size, target, &size, &extent, error, error_capacity) != 0) { free(target); return NULL; }
    *target_size = size;
    return target;
}
