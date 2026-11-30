import pandas as pd, numpy as np, re
from itertools import combinations
from scipy import stats
d = pd.read_csv("resultados_teste.csv")
d["cmax"] = d.cmax.astype(float)
# cota inferior
def le(path):
    t = open(path).read().split(); n, m = int(t[0]), int(t[1]); k = 2
    P = np.array(t[k:k+m*n], dtype=int).reshape(m, n); k += m*n
    S = np.array(t[k:k+m*n*n], dtype=int).reshape(m, n, n)
    return n, m, P, S
lb = {}
for nome in d.instancia.unique():
    n, m, P, S = le("inst/" + nome)
    smin = min(S[i][j][k] for i in range(m) for j in range(n) for k in range(n) if j != k)
    lb[nome] = max(int(P.min(axis=0).max()), int(np.ceil((P.min(axis=0).sum() + (n - m) * smin) / m)))
d["lb"] = d.instancia.map(lb)
best = d.groupby("instancia").cmax.min().rename("mse")
d = d.join(best, on="instancia")
d["rpd"] = 100 * (d.cmax - d.mse) / d.mse
d["gaplb"] = 100 * (d.cmax - d.lb) / d.lb
d.to_csv("resultados_agregados_execucoes.csv", index=False)
M = ["GRE", "RVND", "ILSVND", "ILSRVND", "SA"]
print("== RPD medio por grupo (m x n) e metodo")
g = d.groupby(["m", "n", "metodo"]).rpd.mean().unstack()[M].round(2); print(g)
print("== RPD medio geral"); print(d.groupby("metodo").rpd.mean().reindex(M).round(2))
print("== RPD medio por tipo de setup"); print(d.groupby(["setup", "metodo"]).rpd.mean().unstack()[M].round(2))
print("== melhor (min) por instancia: vezes que cada metodo obteve a MSE")
mi = d.groupby(["instancia", "metodo"]).cmax.min().unstack()[M]
print((mi.eq(mi.min(axis=1), axis=0)).sum())
print("== media das medias por instancia (cmax) e iteracoes")
print(d.groupby(["m","n","metodo"])[["iter","tempo"]].mean().unstack()[("iter")][["ILSVND","ILSRVND","SA"]].round(0))
print("== gap p/ LB (%), melhor ILSRVND medio por grupo")
print(d[d.metodo=="ILSRVND"].groupby(["m","n"]).gaplb.mean().round(1))
# Wilcoxon pareado sobre medias por instancia
mm = d.groupby(["instancia", "metodo"]).cmax.mean().unstack()[M]
for a, b in [("ILSRVND","ILSVND"),("ILSRVND","SA"),("ILSVND","SA"),("ILSRVND","RVND")]:
    diff = mm[a] - mm[b]
    try:
        st = stats.wilcoxon(mm[a], mm[b])
        print(f"Wilcoxon {a} vs {b}: p={st.pvalue:.4f}; {a} menor em {(diff<0).sum()}, maior em {(diff>0).sum()}, igual em {(diff==0).sum()}")
    except Exception as e: print(a, b, e)
# tabela por grupo: media de cmax, melhor, tempo
tab = d.groupby(["m", "n"]).apply(lambda x: pd.Series({"lb": x.drop_duplicates("instancia").lb.mean(), "mse": x.drop_duplicates("instancia").mse.mean()}), include_groups=False)
print(tab.round(1))
