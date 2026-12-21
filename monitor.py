"""Oddzielny pomiar zasobów procesu PI. Wymaga psutil."""
import csv
import subprocess
import sys
import time
from pathlib import Path
import psutil

exe = Path(sys.argv[1]).resolve(strict=True)
with open('cpu.csv', 'x', newline='', encoding='utf-8') as file:
    writer = csv.writer(file)
    writer.writerow(['K', 'watki_procesu', 'cpu_proces_proc', 'MHz', 'cpu_logiczne_proc'])
    for k in (1, 4, 9, 25, 50):
        with subprocess.Popen([str(exe), '3000000000', str(k)]) as p:
            proc = psutil.Process(p.pid)
            time.sleep(.08)
            proc.cpu_percent()
            psutil.cpu_percent(percpu=True)
            threads = proc.num_threads()
            usage = proc.cpu_percent(interval=.5)
            cores = psutil.cpu_percent(percpu=True)
            freq = psutil.cpu_freq()
            writer.writerow([k, threads, usage, round(freq.current) if freq else '', cores])
            file.flush()
            if p.wait():
                raise RuntimeError(k)
