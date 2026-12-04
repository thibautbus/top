/* Applying an IPS patch to the user's ROM, in memory: "PATCH", then records (a 3-byte offset, a 2-byte length and
 * that many bytes; a length of 0: a run, its 2-byte count and its byte), all big-endian, then "EOF" and, optionally, the
 * 3-byte size the target is cut to.
 *
 * The format has no checksum: the caller recognises the patch by its SHA-1 before applying it, and the image it makes
 * by its own.  Every record is bounded; a patch cut short, with bytes past its end or that would make an image past the
 * largest ROM is refused, with the reason. */
#ifndef ORACLES_IPS_H
#define ORACLES_IPS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Whether `data` begins as an IPS patch does ("PATCH"). */
int oracles_ips_is_patch(const uint8_t *data, size_t size);

/* Applies `patch` to `source`.  Returns the target, which the caller frees, and its size: the source's, grown to the
 * last byte a record writes (the bytes it skips 0), or cut to the size after "EOF"; NULL with the reason otherwise. */
uint8_t *oracles_ips_apply(const uint8_t *source, size_t source_size, const uint8_t *patch, size_t patch_size, size_t *target_size,
                           char *error, size_t error_capacity);

#ifdef __cplusplus
}
#endif

#endif
