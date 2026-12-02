import re, glob, os, sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))

def kv(line):
    return {k: v for k, v in re.findall(r'(\w+)=(\S+)', line)}

todo = [tuple(map(int, l.split()[:2])) for l in open('todo40.txt')]
evens = {}
for f in ['res40_part1.txt', 'res40b.txt']:
    for l in open(f):
        x = l.split(); d = kv(l)
        evens[(int(x[0]), int(x[1]))] = [int(t) for t in d['evens'].split(',')]

brent = {}
for f in ['brent_cert115.txt', 'brent_none.txt', 'brent_none2.txt'] + sorted(glob.glob('b2out/*.txt')):
    for l in open(f):
        x = l.split()
        brent[(int(x[0]), int(x[1]))] = (x[2], kv(l))

valid = {}
for f in glob.glob('c2out/*.txt') + glob.glob('c2old/*.txt') + ['cert2_1637.txt']:
    for l in open(f):
        if l.rstrip().endswith(' VALID'):
            x = l.split(); d = kv(l)
            valid[(int(x[0]), int(x[1]))] = (int(d['l']), int(d['p']), int(d['q']))

def finch(a, b):
    e, o = (a, b) if a % 2 == 0 else (b, a)
    return sorted(set([e + 2 * o * k for k in range(e // 2 + 1)] + [(2 * e + 4) * o]))

def pow2(r):
    return r >= 1 and r & (r - 1) == 0

rows, open_rows, missing = [], [], []
for ab in sorted(todo):
    a, b = ab
    E = evens[ab]
    st, d = brent[ab]
    if ab in valid:
        l, p, q = valid[ab]
        M = max(E)
        T = q - p
        assert st == 'CYCLE' and int(d['period']) == q - p and int(d['p']) == p and int(d['q']) == q
        clamped = int(d['preperiodStart']) < p
        rows.append(dict(a=a, b=b, nE=len(E), M=M, l=l, p=p, q=q, T=q - p,
                         pw=(T % M == 0 and pow2(T // M)), fin=(E == finch(a, b)), cl=clamped,
                         odds=int(d['oddsPerPeriod'])))
    elif st == 'NOCYCLE':
        open_rows.append(dict(a=a, b=b, E=E))
    else:
        missing.append(ab)

def tex_int(n):
    s = str(n)
    if len(s) <= 4: return s
    g = []
    while s:
        g.append(s[-3:]); s = s[:-3]
    return '\\,'.join(reversed(g))

with open('paper/table_cert.tex', 'w') as f:
    f.write('{\\small\n\\begin{longtable}{rrrrrrrr}\n')
    f.write('\\caption{Certified pairs $(a,b)$, $b\\le 40$. $|E|$ is the number of even terms and $M$ the largest; $(l,p,q)$ is the certificate; $T=q-p$ is the minimal period of the odd terms, and the odd terms are periodic from $p$ on. ')
    f.write('$^\\ast$: periodicity starts before $p$ (here $p=2l+1$ by construction). $^\\dagger$: $T$ is not of the form $M\\cdot2^j$. $^\\circ$: even terms differ from~\\eqref{eq:finch}.}\\label{tab:cert}\\\\\n')
    hdr = '\\toprule\n$a$ & $b$ & $|E|$ & $M$ & $l$ & $p$ & $q$ & $T$\\\\\n\\midrule\n'
    f.write(hdr + '\\endfirsthead\n' + hdr + '\\endhead\n\\bottomrule\n\\endfoot\n')
    for r in rows:
        mk = ('\\ast' if r['cl'] else '') + ('' if r['pw'] else '\\dagger') + ('' if r['fin'] else '\\circ')
        mk = '$^{' + mk + '}$' if mk else ''
        f.write(f"{r['a']} & {r['b']}{mk} &{r['nE']} & {r['M']} & {r['l']} & {tex_int(r['p'])} & {tex_int(r['q'])} & {tex_int(r['T'])}\\\\\n")
    f.write('\\end{longtable}\n}\n')

with open('paper/table_open.tex', 'w') as f:
    f.write('\\begin{table}[ht]\\centering\\small\n\\caption{Pairs with $b\\le 40$ left open: even terms found up to $4\\cdot 10^8$.}\\label{tab:open}\n')
    f.write('\\begin{tabular}{rrl}\n\\toprule\n$a$ & $b$ & even terms up to $4\\cdot10^8$\\\\\n\\midrule\n')
    for r in open_rows:
        f.write(f"{r['a']} & {r['b']} & {', '.join(map(str, r['E']))}\\\\\n")
    f.write('\\bottomrule\n\\end{tabular}\n\\end{table}\n')

big = [r for r in rows if r['p'] > 10**9]
mx = max(rows, key=lambda r: r['p'])
nf = sum(1 for r in rows if r['fin'])
exc = [r for r in rows if not r['pw']]
with open('paper/numbers.tex', 'w') as f:
    for k, v in [('NPAIRS', len(todo)), ('NCERT', len(rows)), ('NOPEN', len(open_rows)), ('NBIG', len(big)),
                 ('PMAXA', mx['a']), ('PMAXB', mx['b']), ('PMAX', tex_int(mx['p'])), ('NPEREXC', len(exc)), ('NFINCH', nf)]:
        f.write(f'\\newcommand{{\\{k}}}{{{v}}}\n')

with open('results_b40.csv', 'w') as f:
    f.write('a,b,status,num_even,max_even,l,p,q,period,odd_terms_per_period,finch_set,period_is_M_pow2,even_terms\n')
    for r in rows:
        f.write(f"{r['a']},{r['b']},certified,{r['nE']},{r['M']},{r['l']},{r['p']},{r['q']},{r['T']},{r['odds']},{int(r['fin'])},{int(r['pw'])},{' '.join(map(str, evens[(r['a'], r['b'])]))}\n")
    for r in open_rows:
        f.write(f"{r['a']},{r['b']},open,{len(r['E'])},{max(r['E'])},,,,,,{int(r['E'] == finch(r['a'], r['b']))},,{' '.join(map(str, r['E']))}\n")

print('pairs', len(todo), 'cert', len(rows), 'open', len(open_rows), 'missing', len(missing), missing)
print('big', len(big), 'max', mx['a'], mx['b'], mx['p'], 'finch', nf, 'period exceptions', [(r['a'], r['b']) for r in exc])
print('clamped', [(r['a'], r['b']) for r in rows if r['cl']])
