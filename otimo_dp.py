"""Otimo exato de R|Sijk|Cmax para n pequeno:
(1) Held-Karp por maquina: g_i[mask] = menor tempo de conclusao de i processando exatamente 'mask';
(2) minimax sobre particoes: F_i[mask] = min_{sub} max(g_i[sub], F_{i-1}[mask^sub])."""
import sys, glob, subprocess
from mip_pequenas import le
INF = 10**9
def otimo(path):
    n, m, p, S = le(path)
    full = (1 << n) - 1
    G = []
    for i in range(m):
        dp = [[INF]*n for _ in range(1 << n)]
        for j in range(n): dp[1 << j][j] = p[i][j]
        g = [INF]*(1 << n); g[0] = 0
        for mask in range(1, 1 << n):
            row = dp[mask]; best = INF
            for last in range(n):
                v = row[last]
                if v >= INF: continue
                if v < best: best = v
                for nx in range(n):
                    if mask >> nx & 1: continue
                    nv = v + S[i][last][nx] + p[i][nx]
                    nm = mask | (1 << nx)
                    if nv < dp[nm][nx]: dp[nm][nx] = nv
            g[mask] = best
        G.append(g)
    F = G[0][:]
    for i in range(1, m):
        NF = [INF]*(1 << n)
        for mask in range(1 << n):
            sub = mask; best = INF
            while True:
                v = max(G[i][sub], F[mask ^ sub])
                if v < best: best = v
                if sub == 0: break
                sub = (sub - 1) & mask
            NF[mask] = best
        F = NF
    return F[full]
if __name__ == "__main__":
    print("instancia;otimo;ILSRVND_melhor5;ILSVND_melhor5;SA_melhor5;RVND_melhor5;GRE_melhor5")
    for path in sorted(glob.glob("pequenas/*.txt")):
        opt = otimo(path)
        res = {}
        for M in ["ILSRVND", "ILSVND", "SA", "RVND", "GRE"]:
            res[M] = min(int(subprocess.check_output(["./upmsp", path, M, str(sd), "500"]).split()[1]) for sd in range(1, 6))
        print(f"{path.split('/')[-1]};{opt};" + ";".join(str(res[M]) for M in ["ILSRVND","ILSVND","SA","RVND","GRE"]), flush=True)
