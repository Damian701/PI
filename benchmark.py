"""Pomiary PI, zapis danych surowych i wykres trzech serii."""
import argparse
import csv
import math
import subprocess
from pathlib import Path

SIZES = (100_000_000, 1_000_000_000, 3_000_000_000)


def run(exe, n, k):
    """Uruchom jedno obliczenie. Czas pochodzi z zegara C++."""
    result = subprocess.run([str(exe), str(n), str(k)], capture_output=True,
                            text=True, check=True, timeout=300)
    fields = dict(line.split(': ', 1) for line in result.stdout.splitlines())
    pi = float(fields['Wynik PI'])
    seconds = float(fields['Czas obliczen'].split()[0])
    error = abs(pi - math.pi)
    if (int(fields['Watki']) != k or not 0 < seconds < math.inf
            or not error <= 1e-9):
        raise ValueError((n, k, result.stdout))
    return n, k, seconds, pi, error


def measure(exe, path):
    with path.open('x', newline='', encoding='utf-8') as out:
        writer = csv.writer(out)
        writer.writerow(['N', 'K', 'czas_s', 'pi', 'blad'])
        for k in range(1, 51):
            for n in SIZES:
                row = run(exe, n, k)
                writer.writerow(row)
                out.flush()
                print(*row, flush=True)


def plot(path):
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    with path.open(encoding='utf-8') as data:
        rows = list(csv.DictReader(data))
    fig, ax = plt.subplots(figsize=(10, 5), layout='constrained')
    for n, color, marker in zip(SIZES, ['#00776b', '#2058a1', '#b44112'], 'os^'):
        series = sorted((int(r['K']), float(r['czas_s'])) for r in rows
                        if int(r['N']) == n)
        x, y = zip(*series)
        if list(x) != list(range(1, 51)):
            raise ValueError('Niepełna seria pomiarów')
        ax.plot(x, y, color=color, marker=marker, ms=4, lw=1.5,
                label=f'N = {n:,}'.replace(',', ' '))
        k, t = min(series, key=lambda pair: pair[1])
        ax.scatter(k, t, s=95, edgecolor=color, facecolor='none', zorder=4)
        print(f'N={n}: minimum {t:.6f} s, K={k}, przyspieszenie {y[0]/t:.3f}')
    ax.set(xlabel='Liczba wątków roboczych', ylabel='Czas obliczeń [s]',
           xticks=[1, *range(5, 51, 5)], xlim=(0, 51), ylim=(0, None))
    ax.grid(alpha=.22)
    ax.legend(ncol=3, loc='lower center', bbox_to_anchor=(.5, 1), frameon=False)
    for ext in ('png', 'pdf'):
        fig.savefig(path.with_name('wykres.' + ext), dpi=220)
    plt.close(fig)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', nargs='?', type=Path, help='Program PI, pomiń dla wykresu z CSV')
    parser.add_argument('--out', type=Path, default=Path('pomiary'))
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    file = args.out / 'wyniki.csv'
    if args.exe:
        measure(args.exe.resolve(strict=True), file)
    plot(file)
