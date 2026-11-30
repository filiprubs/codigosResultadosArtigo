import glob, subprocess, re, csv, os
import pandas as pd
d = pd.read_csv("resultados_teste.csv"); d = d[d.metodo != "SA"]
def key(f): return tuple(map(int, re.search(r"m(\d+)_n(\d+)_s(\d+)", f).groups()))
rows = []
for path in sorted(glob.glob("inst/*.txt"), key=key):
    m, n, sm = key(path); tl = int(4*n*m/2)
    for sd in range(1, 6):
        r = subprocess.check_output(["./upmsp", path, "SA", str(sd), str(tl), "0.02", "0.0005", "0.00005"]).split()
        rows.append([os.path.basename(path), m, n, sm, "SA", sd, "0.02", int(r[1]), int(r[2]), float(r[3])])
        pd.concat([d, pd.DataFrame(rows, columns=d.columns)]).to_csv("resultados_teste_parcial.csv", index=False)
pd.concat([d, pd.DataFrame(rows, columns=d.columns)]).to_csv("resultados_teste_novo.csv", index=False)
open("sa_fim.txt","w").write("FIM")
