import pulp, sys, glob, subprocess, time, re
def le(path):
    t = open(path).read().split(); n, m = int(t[0]), int(t[1]); k = 2
    p = [[int(t[k + i*n + j]) for j in range(n)] for i in range(m)]; k += m*n
    S = [[[int(t[k + (i*n + j)*n + l]) for l in range(n)] for j in range(n)] for i in range(m)]
    return n, m, p, S
def resolve(path, tl):
    n, m, p, S = le(path)
    N = range(n); M = range(m)
    V = sum(max(p[i][k] for i in M) for k in N) + n*max(max(max(r) for r in S[i]) for i in M)
    pr = pulp.LpProblem("upmsp", pulp.LpMinimize)
    X = {(i,j,k): pulp.LpVariable(f"x_{i}_{j}_{k}", cat="Binary") for i in M for j in range(-1,n) for k in N if j != k}
    C = {k: pulp.LpVariable(f"c_{k}", lowBound=0) for k in N}
    Cmax = pulp.LpVariable("cmax", lowBound=0)
    C0 = 0
    pr += Cmax
    for k in N: pr += pulp.lpSum(X[i,j,k] for i in M for j in range(-1,n) if j != k) == 1
    for j in N: pr += pulp.lpSum(X[i,j,k] for i in M for k in N if k != j) <= 1
    for i in M: pr += pulp.lpSum(X[i,-1,k] for k in N) <= 1
    for i in M:
        for j in N:
            for k in N:
                if j == k: continue
                pr += pulp.lpSum(X[i,h,j] for h in range(-1,n) if h != j and h != k) >= X[i,j,k]
    for i in M:
        for j in range(-1,n):
            for k in N:
                if j == k: continue
                cj = C0 if j == -1 else C[j]
                sj = 0 if j == -1 else S[i][j][k]
                pr += C[k] + V*(1 - X[i,j,k]) >= cj + sj + p[i][k]
    for k in N: pr += Cmax >= C[k]
    t0 = time.time()
    pr.solve(pulp.PULP_CBC_CMD(msg=0, timeLimit=tl, threads=1))
    return pulp.value(Cmax), pulp.LpStatus[pr.status], time.time() - t0
if __name__ == "__main__":
    tl = int(sys.argv[1])
    print("instancia;mip;status;t_mip;ils_melhor")
    for path in sorted(glob.glob("pequenas/*_s9.txt") + glob.glob("pequenas/*_s99.txt")):
        v, st, t = resolve(path, tl)
        bs = min(int(subprocess.check_output(["./upmsp", path, "ILSRVND", str(sd), "1000"]).split()[1]) for sd in range(1, 6))
        print(f"{path.split('/')[-1]};{v:.0f};{st};{t:.1f};{bs}", flush=True)
