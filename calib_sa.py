import glob, subprocess, re, os, csv
cfgs = [(0.02,0.0005),(0.005,0.0002),(0.002,0.0001),(0.0005,0.00005),(0.05,0.001)]
rows = []
for path in sorted(glob.glob("calib/*.txt")):
    m, n, sm = map(int, re.search(r"m(\d+)_n(\d+)_s(\d+)", path).groups()); tl = int(4*n*m/2)
    for (a, b) in cfgs:
        for sd in range(1, 4):
            r = subprocess.check_output(["./upmsp", path, "SA", str(sd), str(tl), "0.02", str(a), str(b)]).split()
            rows.append((os.path.basename(path), a, b, sd, int(r[1])))
with open("calib_sa.csv", "w") as f:
    w = csv.writer(f); w.writerow(["instancia","t0f","tff","semente","cmax"]); w.writerows(rows)
open("calib_sa_fim.txt","w").write("FIM")
