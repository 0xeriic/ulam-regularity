import sys


def ulam(a, b, N):
    U = [a, b]
    S = {a, b}
    for n in range(b + 1, N + 1):
        c = 0
        for u in U:
            if 2 * u >= n:
                break
            if n - u in S:
                c += 1
                if c > 1:
                    break
        if c == 1:
            U.append(n)
            S.add(n)
    return U


if __name__ == "__main__":
    a, b, N = map(int, sys.argv[1:4])
    print("\n".join(map(str, ulam(a, b, N))))
