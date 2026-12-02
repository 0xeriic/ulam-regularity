# Regularity certificates for two-generator Ulam sequences

Code and data for the preprint *Regularity certificates for two-generator Ulam sequences with very long transients* by Eric Andrei Pupaza Mateica (EINA, Universidad de Zaragoza, ORCID 0009-0002-7693-8196).

For coprime `a < b`, the Ulam sequence U(a,b) starts with `a, b`. Each later term is the least integer that is a sum of two distinct earlier terms in exactly one way. Theorem 4.1 of Hinman, Kuca, Schlesinger and Sheydvasser (arXiv:1711.00145) gives a finite certificate `(l, p, q)` showing that U(a,b) has finitely many even terms, and hence that it is regular.

We certify 213 of the 230 pairs with `b <= 40` that are conjectured to have finitely many even terms and were not settled before. The remaining 17 pairs are open. The full list is in `data/results_b40.csv`.

## Programs (`src/`)

| File | Usage | Role |
|---|---|---|
| `ulam_cert.c` | `ulam_cert a b Nmax` / `ulam_cert dump a b N` / `ulam_cert verify a b l p q` | Exact generator, hash search for certificates up to `Nmax`, and an in-memory verifier |
| `brent.c` | `brent a b N0 maxsteps` | Brent cycle detection on the automaton for the odd terms. It proposes `(l,p,q)` and gives the period and the start of periodicity |
| `cert2.c` | `cert2 a b l p q N0` | Streaming verifier of every hypothesis of HKSS Theorem 4.1. Its memory use does not depend on `q`. This program is the proof |
| `naive.py` | `python naive.py a b N` | Direct implementation of the definition, used for cross-checks |
| `pairs.py` | `python pairs.py 40` | Lists the pairs considered |
| `make_tables.py` | `python make_tables.py` | Builds the tables of the paper and the CSV from the raw outputs, which must be in the same directory as the script, with a `paper/` subdirectory |

Compile with `gcc -O2 -march=native`. Use a 64-bit compiler, because a 32-bit build runs out of memory.

## Data (`data/`)

- `results_b40.csv`: one row per pair. Columns: status, number of even terms, largest even term, certificate `(l,p,q)`, minimal period, terms per period, whether the even terms match Finch's conjectured set, whether the period has the form `M*2^j`, and the even terms.
- `raw/c2out`, `raw/c2old`, `raw/cert2_1637.txt`: `cert2` output, one line per certified pair, all ending in `VALID`. All runs used `N0 = 2000000`.
- `raw/vout`: `ulam_cert verify` output for the 115 certificates found by the hash search.
- `raw/negout`: negative tests `(l,p,q+2)` and `(l,p-2,q-2)`. All 282 runs end in `INVALID` with `window=0`.
- `raw/brent_*.txt`: output of the cycle detection.
- `raw/b2out`: cycle detection with `10^12` steps for the 22 pairs that had no cycle in the first runs. It found cycles for 5 of them.
- `raw/res40_part1.txt`, `raw/res40b.txt`: hash search up to `N = 4*10^8`, including the even terms found.
- `validation/`: comparison with the OEIS b-file of A002858, and comparison of the C generator with `naive.py`.

## Paper

`paper/` contains the LaTeX source and the PDF.

## License

The code in `src/` is under the MIT License (`LICENSE`). The data in `data/` and the paper in `paper/` are under CC BY 4.0 (`LICENSE-DATA`).

## Citation

Eric Andrei Pupaza Mateica, *Regularity certificates for two-generator Ulam sequences with very long transients*, Zenodo, 2026. https://doi.org/10.5281/zenodo.24740667
