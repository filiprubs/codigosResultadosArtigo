import sys, glob, subprocess, re, csv, os
# uso: roda.py dir saida.csv metodos(csv) nexec fator_ms [perturb]
d, out, metodos, nexec, fator = sys.argv[1], sys.argv[2], sys.argv[3].split(","), int(sys.argv[4]), float(sys.argv[5])
pert = sys.argv[6] if len(sys.argv) > 6 else "0.10"
def sort_key(f):
    m = re.search(r"m(\d+)_n(\d+)_s(\d+)", f); return tuple(map(int, m.groups()))
with open(out, "w", newline="") as fo:
    w = csv.writer(fo); w.writerow(["instancia", "m", "n", "setup", "metodo", "semente", "pert", "cmax", "iter", "tempo"])
    for path in sorted(glob.glob(d + "/*.txt"), key=sort_key):
        m, n, sm = sort_key(path)
        tl = int(fator * n * (m / 2))
        for M in metodos:
            for sd in range(1, nexec + 1):
                r = subprocess.check_output(["./upmsp", path, M, str(sd), str(tl), pert]).split()
                w.writerow([os.path.basename(path), m, n, sm, M, sd, pert, r[1].decode(), r[2].decode(), r[3].decode()])
                fo.flush()
