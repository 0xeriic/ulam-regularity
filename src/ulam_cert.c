#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>

typedef int64_t i64;

typedef struct {
    i64 a, b, N;
    unsigned char *in;
    uint32_t *odd; i64 nodd, capodd;
    i64 *E; int nE, capE;
} Ulam;

static void *xrealloc(void *p, size_t s) {
    void *r = realloc(p, s);
    if (!r) { fprintf(stderr, "out of memory\n"); exit(3); }
    return r;
}

static void push_odd(Ulam *U, i64 x) {
    if (U->nodd >= U->capodd) { U->capodd *= 2; U->odd = xrealloc(U->odd, sizeof(uint32_t) * U->capodd); }
    U->odd[U->nodd++] = (uint32_t)x;
}

static void push_even(Ulam *U, i64 x) {
    if (U->nE >= U->capE) { U->capE *= 2; U->E = xrealloc(U->E, sizeof(i64) * U->capE); }
    U->E[U->nE++] = x;
}

static void gen(Ulam *U, i64 a, i64 b, i64 N) {
    U->a = a; U->b = b; U->N = N;
    U->in = calloc(N + 1, 1);
    if (!U->in) { fprintf(stderr, "out of memory\n"); exit(3); }
    U->capodd = 1024; U->nodd = 0; U->odd = xrealloc(NULL, sizeof(uint32_t) * U->capodd);
    U->capE = 64; U->nE = 0; U->E = xrealloc(NULL, sizeof(i64) * U->capE);
    i64 init[2] = {a, b};
    for (int i = 0; i < 2; i++) {
        i64 x = init[i];
        U->in[x] = 1;
        if (x & 1) push_odd(U, x); else push_even(U, x);
    }
    for (i64 n = b + 1; n <= N; n++) {
        int c = 0;
        if (n & 1) {
            for (int i = 0; i < U->nE && c < 2; i++) {
                i64 e = U->E[i];
                if (e < n && U->in[n - e]) c++;
            }
        } else {
            for (int i = 0; i < U->nE && c < 2; i++)
                for (int j = i + 1; j < U->nE && c < 2; j++)
                    if (U->E[i] + U->E[j] == n) c++;
            for (i64 k = 0; k < U->nodd && c < 2; k++) {
                i64 u = U->odd[k];
                if (2 * u >= n) break;
                if (U->in[n - u]) c++;
            }
        }
        if (c == 1) {
            U->in[n] = 1;
            if (n & 1) push_odd(U, n); else push_even(U, n);
        }
    }
}

static void freeU(Ulam *U) { free(U->in); free(U->odd); free(U->E); }

static int window_eq(Ulam *U, i64 p, i64 q, i64 l) {
    for (i64 i = 0; i <= l - 2; i++)
        if (U->in[p + 2 * i] != U->in[q + 2 * i]) return 0;
    return 1;
}

static i64 collisions;
static i64 WINDOW_D = (i64)1 << 25;

static i64 slot_of(uint64_t h, i64 cap) {
    uint64_t x = h ^ (h >> 29); x *= 0xBF58476D1CE4E5B9ULL; x ^= x >> 32;
    return (i64)(x & (uint64_t)(cap - 1));
}

static void rebuild(uint64_t **K, uint32_t **V, i64 cap, i64 minv) {
    uint64_t *k2 = xrealloc(NULL, sizeof(uint64_t) * cap);
    uint32_t *v2 = xrealloc(NULL, sizeof(uint32_t) * cap);
    for (i64 i = 0; i < cap; i++) v2[i] = 0;
    for (i64 i = 0; i < cap; i++) if ((*V)[i] && (i64)(*V)[i] >= minv) {
        i64 s = slot_of((*K)[i], cap);
        while (v2[s]) s = (s + 1) & (cap - 1);
        k2[s] = (*K)[i]; v2[s] = (*V)[i];
    }
    free(*K); free(*V); *K = k2; *V = v2;
}

static int search(Ulam *U, i64 l, i64 *P, i64 *Q) {
    i64 N = U->N, L = l - 1;
    i64 last = N - 2 * (L - 1);
    if (last < 1) return 0;
    i64 D = WINDOW_D, cap = 1;
    while (cap < 2 * D && cap < N) cap <<= 1;
    uint64_t *K = xrealloc(NULL, sizeof(uint64_t) * cap);
    uint32_t *V = xrealloc(NULL, sizeof(uint32_t) * cap);
    for (i64 i = 0; i < cap; i++) V[i] = 0;
    const uint64_t B = 0x9E3779B97F4A7C15ULL;
    uint64_t BL = 1; for (i64 i = 0; i < L - 1; i++) BL *= B;
    uint64_t h = 0;
    for (i64 i = 0; i < L; i++) h = h * B + (uint64_t)(U->in[1 + 2 * i] + 1);
    int found = 0;
    i64 next_rebuild = D;
    for (i64 k = 1; k <= last; k += 2) {
        if (k > 1) h = (h - BL * (uint64_t)(U->in[k - 2] + 1)) * B + (uint64_t)(U->in[k + 2 * (L - 1)] + 1);
        if (k >= next_rebuild) { rebuild(&K, &V, cap, k - D); next_rebuild = k + D; }
        i64 s = slot_of(h, cap), match = -1;
        while (V[s]) {
            if (K[s] == h && (i64)V[s] >= k - D) {
                if (window_eq(U, V[s], k, l)) { match = s; break; }
                collisions++;
            }
            s = (s + 1) & (cap - 1);
        }
        if (match >= 0) {
            i64 p = V[match];
            if (k >= 2 * l && 3 * k - p <= N) { *P = p; *Q = k; found = 1; break; }
            V[match] = (uint32_t)k;
        } else { K[s] = h; V[s] = (uint32_t)k; }
    }
    free(K); free(V);
    return found;
}

static i64 choose_l(Ulam *U) {
    i64 maxE = 0;
    for (int i = 0; i < U->nE; i++) if (U->E[i] > maxE) maxE = U->E[i];
    i64 l = maxE / 2 + 1, lb = (U->b + 2) / 2 + 1;
    return l < lb ? lb : l;
}

int main(int argc, char **argv) {
    if (argc == 5 && strcmp(argv[1], "dump") == 0) {
        Ulam U; gen(&U, atoll(argv[2]), atoll(argv[3]), atoll(argv[4]));
        for (i64 n = 1; n <= U.N; n++) if (U.in[n]) printf("%" PRId64 "\n", n);
        freeU(&U); return 0;
    }
    if (argc == 7 && strcmp(argv[1], "verify") == 0) {
        i64 a = atoll(argv[2]), b = atoll(argv[3]), l = atoll(argv[4]), p = atoll(argv[5]), q = atoll(argv[6]);
        i64 N = 3 * q - p;
        if (q + 2 * (l - 2) > N) N = q + 2 * (l - 2);
        Ulam U; gen(&U, a, b, N);
        int c1 = (p % 2 == 1) && (q % 2 == 1) && p > 0 && p < q;
        int c2 = q >= 2 * l;
        int c3 = a < b && b < 2 * l - 2;
        int c4 = window_eq(&U, p, q, l);
        int c5 = 1;
        for (int i = 0; i < U.nE; i++) if (U.E[i] >= 2 * l && U.E[i] <= 3 * q - p) c5 = 0;
        printf("%" PRId64 " %" PRId64 " verify l=%" PRId64 " p=%" PRId64 " q=%" PRId64 ": odd=%d q>=2l=%d a<b<2l-2=%d window=%d noeven=%d => %s\n",
               a, b, l, p, q, c1, c2, c3, c4, c5, (c1 && c2 && c3 && c4 && c5) ? "VALID" : "INVALID");
        freeU(&U); return 0;
    }
    if (argc < 4) { fprintf(stderr, "usage: a b Nmax [N0] | dump a b N | verify a b l p q\n"); return 1; }
    i64 a = atoll(argv[1]), b = atoll(argv[2]), Nmax = atoll(argv[3]);
    i64 N = argc > 4 ? atoll(argv[4]) : 100000;
    if (argc > 5) WINDOW_D = atoll(argv[5]);
    for (;;) {
        if (N > Nmax) N = Nmax;
        Ulam U; gen(&U, a, b, N);
        i64 l = choose_l(&U), P = 0, Q = 0;
        int ok = U.nE < 100000 && search(&U, l, &P, &Q);
        if (ok || N >= Nmax) {
            printf("%" PRId64 " %" PRId64 " %s l=%" PRId64 " p=%" PRId64 " q=%" PRId64 " bound=%" PRId64 " N=%" PRId64 " nE=%d coll=%" PRId64 " evens=",
                   a, b, ok ? "CERT" : "NONE", l, P, Q, ok ? 3 * Q - P : 0, N, U.nE, collisions);
            for (int i = 0; i < U.nE && i < 40; i++) printf("%s%" PRId64, i ? "," : "", U.E[i]);
            if (U.nE > 40) printf(",...");
            printf("\n");
            freeU(&U); return ok ? 0 : 2;
        }
        freeU(&U);
        N *= 2;
    }
}
