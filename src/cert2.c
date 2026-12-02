#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>

typedef int64_t i64;

int main(int argc, char **argv) {
    if (argc < 7) { fprintf(stderr, "usage: a b l p q N0\n"); return 1; }
    i64 a = atoll(argv[1]), b = atoll(argv[2]), l = atoll(argv[3]), p = atoll(argv[4]), q = atoll(argv[5]), N0 = atoll(argv[6]);
    i64 bound = 3 * q - p;
    if (q + 2 * (l - 2) > bound) bound = q + 2 * (l - 2);
    unsigned char *in = calloc(N0 + 1, 1);
    i64 E[64]; int ne = 0;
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
            else { if (ne >= 64) { printf("%" PRId64 " %" PRId64 " FAIL manyevens\n", a, b); return 2; } E[ne++] = n; }
        }
    }
    i64 M = 0; for (int i = 0; i < ne; i++) if (E[i] > M) M = E[i];
    i64 Umax = 1 << 17; if (Umax > N0 / 4) Umax = N0 / 4;
    i64 ns = 0; while (ns < no && odd[ns] <= Umax) ns++;
    i64 R = 1; while (R < M + Umax + 4) R <<= 1;
    i64 mask = R - 1;
    unsigned char *buf = calloc(R, 1);
    for (i64 n = N0 - R + 1; n <= N0; n++) if (n >= 1) buf[n & mask] = in[n];
    unsigned char *wp = malloc(l), *wq = malloc(l);
    int c1 = (p % 2 == 1) && (q % 2 == 1) && p > 0 && p < q;
    int c2 = q >= 2 * l;
    int c3 = a < b && b < 2 * l - 2;
    int c5 = 1;
    for (int i = 0; i < ne; i++) if (E[i] >= 2 * l && E[i] <= bound) c5 = 0;
    for (i64 i = 0; i <= l - 2; i++) {
        if (p + 2 * i <= N0) wp[i] = in[p + 2 * i];
        if (q + 2 * i <= N0) wq[i] = in[q + 2 * i];
    }
    if (N0 < 4 * M + 10 || N0 < 2 * l + 10 || p + 2 * (l - 2) > N0 && p <= N0) { fprintf(stderr, "bad N0\n"); return 1; }
    i64 hard = 0, firsthard = 0;
    for (i64 n = N0 + 1; n <= bound; n++) {
        unsigned char v;
        if (n & 1) {
            int c = 0;
            for (int i = 0; i < ne && c < 2; i++) c += buf[(n - E[i]) & mask];
            v = (c == 1);
            if (n >= p && n <= p + 2 * (l - 2) && ((n - p) & 1) == 0) wp[(n - p) / 2] = v;
            if (n >= q && n <= q + 2 * (l - 2) && ((n - q) & 1) == 0) wq[(n - q) / 2] = v;
        } else {
            int c = 0;
            for (i64 k = 0; k < ns && c < 2; k++) c += buf[(n - odd[k]) & mask];
            if (c < 2) { hard++; if (!firsthard) firsthard = n; c5 = 0; }
            v = 0;
        }
        buf[n & mask] = v;
    }
    int c4 = memcmp(wp, wq, l - 1) == 0;
    printf("%" PRId64 " %" PRId64 " cert2 l=%" PRId64 " p=%" PRId64 " q=%" PRId64 " bound=%" PRId64 " M=%" PRId64 " nE=%d ns=%" PRId64 ": odd=%d q>=2l=%d a<b<2l-2=%d window=%d noeven=%d hard=%" PRId64 " firsthard=%" PRId64 " => %s\n",
           a, b, l, p, q, bound, M, ne, ns, c1, c2, c3, c4, c5, hard, firsthard, (c1 && c2 && c3 && c4 && c5) ? "VALID" : "INVALID");
    return (c1 && c2 && c3 && c4 && c5) ? 0 : 2;
}
