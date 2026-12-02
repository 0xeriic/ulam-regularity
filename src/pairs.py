import sys
from math import gcd
B = int(sys.argv[1])
hkss = {tuple(map(int, l.split()[:2])) for l in open('hkss_table.txt')}
for b in range(2, B + 1):
    for a in range(1, b):
        if gcd(a, b) != 1:
            continue
        finch = (a == 2 and b >= 5) or a == 4 or (a, b) == (5, 6) or (a >= 6 and (a % 2 == 0 or b % 2 == 0))
        if not finch or a == 2 or (a == 4 and b % 4 == 1):
            continue
        tag = 'hkss' if (a, b) in hkss else 'new'
        print(a, b, tag)
