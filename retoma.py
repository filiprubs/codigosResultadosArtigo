import glob, subprocess, re, csv, os
out = "resultados_teste.csv"
feito = set()
for r in csv.DictReader(open(out)):
    feito.add((r["instancia"], r["metodo"], int(r["semente"])))
def key(f):
    return tuple(map(int, re.search(r"m(\d+)_n(\d+)_s(\d+)", f).groups()))
with open(out, "a", newline="") as fo:
    w = csv.writer(fo)
    for path in sorted(glob.glob("inst/*.txt"), key=key):
        m, n, sm = key(path); tl = int(4 * n * (m / 2)); nome = os.path.basename(path)
        for M in ["GRE","RVND","ILSVND","ILSRVND","SA"]:
            for sd in range(1, 6):
                if (nome, M, sd) in feito: continue
                r = subprocess.check_output(["./upmsp", path, M, str(sd), str(tl), "0.02"]).split()
                w.writerow([nome, m, n, sm, M, sd, "0.02", r[1].decode(), r[2].decode(), r[3].decode()]); fo.flush()
open("principal_fim.txt", "w").write("FIM")
