/* The IPS applier on patches built here: records, runs, growth, the size after "EOF", and the refusals. */
#include "ips.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(condition) do { if (!(condition)) { failures++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition); } } while (0)

typedef struct patch { uint8_t data[256]; size_t size; } patch;

static void bytes(patch *p, const void *b, size_t n) { memcpy(p->data + p->size, b, n); p->size += n; }
static void be(patch *p, unsigned v, unsigned n) { for (unsigned i = n; i-- > 0;) p->data[p->size++] = (uint8_t)(v >> (8u * i)); }
static void record(patch *p, unsigned offset, const char *b) { be(p, offset, 3); be(p, (unsigned)strlen(b), 2); bytes(p, b, strlen(b)); }
static void run(patch *p, unsigned offset, unsigned count, uint8_t value) { be(p, offset, 3); be(p, 0, 2); be(p, count, 2); p->data[p->size++] = value; }

static const uint8_t source[16] = { 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P' };

/* Two records and a run within the source, a record that grows it past a gap. */
static void build(patch *p)
{
    memset(p, 0, sizeof *p);
    bytes(p, "PATCH", 5);
    record(p, 1, "xy");
    run(p, 6, 3, 'z');
    record(p, 15, "Q");
    record(p, 18, "RS");
}

int main(void)
{
    patch p;
    build(&p);
    bytes(&p, "EOF", 3);
    char error[256] = "";
    size_t size = 0;
    uint8_t *target = oracles_ips_apply(source, sizeof source, p.data, p.size, &size, error, sizeof error);
    static const uint8_t grown[20] = { 'A', 'x', 'y', 'D', 'E', 'F', 'z', 'z', 'z', 'J', 'K', 'L', 'M', 'N', 'O', 'Q', 0, 0, 'R', 'S' };
    CHECK(target && size == sizeof grown && !memcmp(target, grown, sizeof grown));
    free(target);
    CHECK(oracles_ips_is_patch(p.data, p.size) && !oracles_ips_is_patch(source, sizeof source));

    /* The size after "EOF" cuts the target, past a record that wrote beyond it. */
    build(&p);
    bytes(&p, "EOF", 3);
    be(&p, 10, 3);
    target = oracles_ips_apply(source, sizeof source, p.data, p.size, &size, error, sizeof error);
    CHECK(target && size == 10u && !memcmp(target, grown, 10));
    free(target);

    /* A run that writes past the source alone. */
    memset(&p, 0, sizeof p);
    bytes(&p, "PATCH", 5);
    run(&p, 16, 4, 0xff);
    bytes(&p, "EOF", 3);
    target = oracles_ips_apply(source, sizeof source, p.data, p.size, &size, error, sizeof error);
    CHECK(target && size == 20u && !memcmp(target, source, 16) && target[16] == 0xff && target[19] == 0xff);
    free(target);

    /* Refused, with the reason: no "PATCH", cut short anywhere, no "EOF", bytes past it, an empty run, past 8 MiB. */
    CHECK(!oracles_ips_apply(source, sizeof source, source, sizeof source, &size, error, sizeof error) && strstr(error, "not an IPS patch"));
    build(&p);
    bytes(&p, "EOF", 3);
    for (size_t cut = 5; cut < p.size; cut++) {
        error[0] = 0;
        target = oracles_ips_apply(source, sizeof source, p.data, cut, &size, error, sizeof error);
        CHECK(!target && strstr(error, "cut short"));
        free(target);
    }
    bytes(&p, "x", 1);
    CHECK(!oracles_ips_apply(source, sizeof source, p.data, p.size, &size, error, sizeof error) && strstr(error, "bytes past its end"));
    memset(&p, 0, sizeof p);
    bytes(&p, "PATCH", 5);
    run(&p, 2, 0, 'z');
    bytes(&p, "EOF", 3);
    CHECK(!oracles_ips_apply(source, sizeof source, p.data, p.size, &size, error, sizeof error) && strstr(error, "run of no byte"));
    memset(&p, 0, sizeof p);
    bytes(&p, "PATCH", 5);
    run(&p, 0xfffff0u, 0x20, 'z');
    bytes(&p, "EOF", 3);
    CHECK(!oracles_ips_apply(source, sizeof source, p.data, p.size, &size, error, sizeof error) && strstr(error, "past the largest ROM"));
    memset(&p, 0, sizeof p);
    bytes(&p, "PATCH", 5);
    bytes(&p, "EOF", 3);
    be(&p, 0, 3);
    CHECK(!oracles_ips_apply(source, sizeof source, p.data, p.size, &size, error, sizeof error) && strstr(error, "no size"));

    if (failures) fprintf(stderr, "%d failure(s)\n", failures);
    else printf("ips: all checks passed\n");
    return failures ? 1 : 0;
}
