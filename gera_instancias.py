"""Gera instancias R|Sijk|Cmax seguindo o esquema de Vallada e Ruiz (2011):
p_ij ~ U[1,99]; S_ijk ~ U[1,9], U[1,49], U[1,99] ou U[1,124]; setup inicial nulo."""
import numpy as np, os, sys
def gera(path, m, n, smax, seed):
    r = np.random.default_rng(seed)
    p = r.integers(1, 100, size=(m, n))
    S = r.integers(1, smax + 1, size=(m, n, n))
    for i in range(m):
        np.fill_diagonal(S[i], 0)
    with open(path, "w") as f:
        f.write(f"{n} {m}\n")
        for i in range(m): f.write(" ".join(map(str, p[i])) + "\n")
        for i in range(m):
            for j in range(n): f.write(" ".join(map(str, S[i, j])) + "\n")
if __name__ == "__main__":
    out, kind = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    smaxs = [9, 49, 99, 124]
    if kind == "teste":
        groups = [(5,30),(10,50),(10,100),(15,100),(20,150),(25,200)]
        base = 1000
    elif kind == "calib":
        groups = [(10,50),(15,100)]
        base = 5000
    elif kind == "pequenas":
        groups = [(2,8),(2,10),(3,10),(3,12)]
        base = 9000
    c = 0
    for (m, n) in groups:
        for sm in smaxs:
            gera(f"{out}/m{m}_n{n}_s{sm}.txt", m, n, sm, base + c); c += 1
