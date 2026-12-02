#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>

typedef int64_t i64;

typedef struct {
    unsigned char *buf; i64 W, mask, j; uint64_t h;
} St;

static i64 nE; static i64 Eh[64]; static uint64_t BW; static const uint64_t B = 0x9E3779B97F4A7C15ULL;

static inline unsigned char bit(St *s, i64 j) { return s->buf[j & s->mask]; }

static inline void step(St *s) {
    i64 j = s->j; int c = 0;
    for (int i = 0; i < nE && c < 2; i++) c += bit(s, j - Eh[i]);
    unsigned char nb = (c == 1);
    unsigned char ob = bit(s, j - s->W);
    s->buf[j & s->mask] = nb;
    s->h = s->h * B + nb - BW * ob;
    s->j = j + 1;
}

static int eq(St *x, St *y) {
    if (x->h != y->h) return 0;
    for (i64 i = 1; i <= x->W; i++) if (bit(x, x->j - i) != bit(y, y->j - i)) return 0;
    return 1;
}

static void copy(St *d, St *s) {
    d->W = s->W; d->mask = s->mask; d->j = s->j; d->h = s->h;
    for (i64 i = 1; i <= s->W; i++) d->buf[(s->j - i) & s->mask] = bit(s, s->j - i);
}

int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage: a b N0 maxsteps\n"); return 1; }
    i64 a = atoll(argv[1]), b = atoll(argv[2]), N0 = atoll(argv[3]), maxsteps = atoll(argv[4]);
    unsigned char *in = calloc(N0 + 1, 1);
    i64 *E = malloc(sizeof(i64) * 100000); int ne = 0;
    i64 cap = 1 << 20, no = 0; i64 *odd = malloc(sizeof(i64) * cap);
    i64 init[2] = {a, b};
    for (int i = 0; i < 2; i++) { in[init[i]] = 1; if (init[i] & 1) odd[no++] = init[i]; else E[ne++] = init[i]; }
    for (i64 n = b + 1; n <= N0; n++) {
        int c = 0;
        if (n & 1) { for (int i = 0; i < ne && c < 2; i++) if (E[i] < n && in[n - E[i]]) c++; }
        else {
            for (int i = 0; i < ne && c < 2; i++) for (int k = i + 1; k < ne && c < 2; k++) if (E[i] + E[k] == n) c++;
            for (i64 k = 0; k < no && c < 2; k++) { if (2 * odd[k] >= n) break; if (in[n - odd[k]]) c++; }
        }
        if (c == 1) {
            in[n] = 1;
            if (n & 1) { if (no >= cap) { cap *= 2; odd = realloc(odd, sizeof(i64) * cap); } odd[no++] = n; }
            else { if (ne >= 100000) { printf("%" PRId64 " %" PRId64 " MANYEVENS\n", a, b); return 2; } E[ne++] = n; }
        }
    }
    if (ne > 64) { printf("%" PRId64 " %" PRId64 " MANYEVENS nE=%d\n", a, b, ne); return 2; }
    i64 M = 0; for (int i = 0; i < ne; i++) if (E[i] > M) M = E[i];
    if (N0 < 4 * M + 10) { fprintf(stderr, "N0 too small\n"); return 1; }
    nE = ne; for (int i = 0; i < ne; i++) Eh[i] = E[i] / 2;
    i64 W = M / 2; i64 sz = 1; while (sz < W + 1) sz <<= 1;
    BW = 1; for (i64 i = 0; i < W; i++) BW *= B;
    i64 j0 = W + 1; if (j0 < (b + 1) / 2 + 1) j0 = (b + 1) / 2 + 1;
    St s0 = { calloc(sz, 1), W, sz - 1, j0, 0 };
    for (i64 i = W; i >= 1; i--) { i64 jj = j0 - i; unsigned char v = in[2 * jj + 1]; s0.buf[jj & s0.mask] = v; s0.h = s0.h * B + v; }
    St T = { calloc(sz, 1), 0, 0, 0, 0 }, H = { calloc(sz, 1), 0, 0, 0, 0 };
    copy(&T, &s0); copy(&H, &s0); step(&H);
    i64 power = 1, lam = 1, steps = 1;
    while (!eq(&T, &H)) {
        if (power == lam) { copy(&T, &H); power *= 2; lam = 0; }
        step(&H); lam++; steps++;
        if (steps > maxsteps) { printf("%" PRId64 " %" PRId64 " NOCYCLE steps=%" PRId64 " M=%" PRId64 " nE=%d\n", a, b, steps, M, ne); return 2; }
    }
    copy(&T, &s0); copy(&H, &s0);
    for (i64 i = 0; i < lam; i++) step(&H);
    while (!eq(&T, &H)) { step(&T); step(&H); }
    i64 jstart = T.j - W;
    i64 cnt = 0; St C = { calloc(sz, 1), 0, 0, 0, 0 }; copy(&C, &T);
    for (i64 i = 0; i < lam; i++) { step(&C); cnt += bit(&C, C.j - 1); }
    i64 p = 2 * jstart + 1, l = M / 2 + 1, lb = (b + 2) / 2 + 1; if (l < lb) l = lb;
    if (p < 2 * l + 1) p = 2 * l + 1;
    i64 q = p + 2 * lam;
    printf("%" PRId64 " %" PRId64 " CYCLE M=%" PRId64 " nE=%d period=%" PRId64 " oddsPerPeriod=%" PRId64 " preperiodStart=%" PRId64 " l=%" PRId64 " p=%" PRId64 " q=%" PRId64 " bound=%" PRId64 "\n",
           a, b, M, ne, 2 * lam, cnt, 2 * jstart + 1, l, p, q, 3 * q - p);
    return 0;
}
