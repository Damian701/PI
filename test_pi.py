"""Testy wykonywalnego programu PI. Użycie: python test_pi.py ścieżka."""
import math
import subprocess
import sys
from pathlib import Path

exe = Path(sys.argv[1]).resolve(strict=True)


def check(args, code=0, stdin=''):
    p = subprocess.run([str(exe), *map(str, args)], text=True,
                       capture_output=True, input=stdin, timeout=15)
    if p.returncode != code:
        raise AssertionError((args, p.returncode, p.stderr))
    return p.stdout


cases = [(1, 1), (2, 50), (10, 3), (49, 49), (101, 50), (100003, 7)]
bad = [(0, 1), (-1, 1), (1, 0), (1, -3), (10, 51), ('12x', 1),
       (10, 'a'), (2**63, 1), (10,), (3, 2, 1)]
for n, k in cases:
    out = check([n, k])
    ref = math.fsum(4 / (1 + ((i + .5) / n)**2) for i in range(n)) / n
    pi = float(out.split('Wynik PI: ')[1].split()[0])
    if not math.isclose(pi, ref, rel_tol=0, abs_tol=1e-12):
        raise AssertionError((n, k, pi, ref))
    if f'Watki: {min(n,k)}\n' not in out:
        raise AssertionError(out)
for args in bad:
    check(args, 1)
if 'Wynik PI: 3.200000' not in check([], stdin='1\n1\n'):
    raise AssertionError('Tryb interaktywny')
print(f'OK: {len(cases)} obliczeń, {len(bad)} błędnych wejść, tryb interaktywny')
