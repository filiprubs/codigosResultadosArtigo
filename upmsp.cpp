// R | S_ijk | Cmax  --  ILS + RVND (proposto), ILS + VND, SA e construtivo guloso
// Uso: ./upmsp instancia.txt metodo semente tempo_ms [perturb_frac]
//  metodo: GRE | RVND | ILSVND | ILSRVND | SA
// Saida (uma linha): metodo cmax iteracoes tempo_s
#include <bits/stdc++.h>
using namespace std;
using Clock = chrono::steady_clock;

int n, m;
vector<int> P;  // P[i*n+j]
vector<int> S;  // S[(i*n+j)*n+k]
inline int p(int i, int j) { return P[i * n + j]; }
inline int s(int i, int j, int k) { return S[((size_t)i * n + j) * n + k]; }

mt19937_64 rng;
inline int rnd(int a) { return (int)(rng() % (unsigned long long)a); }  // [0,a)

struct Sol {
  vector<vector<int>> seq;
  vector<int> C;
  long long sum = 0;
  int cmax = 0;
};

int calcC(int i, const vector<int>& q) {
  int t = 0, prev = -1;
  for (int j : q) {
    t += p(i, j) + (prev >= 0 ? s(i, prev, j) : 0);
    prev = j;
  }
  return t;
}
void refresh(Sol& x) {
  x.sum = 0;
  x.cmax = 0;
  for (int i = 0; i < m; i++) {
    x.C[i] = calcC(i, x.seq[i]);
    x.sum += x.C[i];
    x.cmax = max(x.cmax, x.C[i]);
  }
}
void recomp(Sol& x, int i) {
  x.sum -= x.C[i];
  x.C[i] = calcC(i, x.seq[i]);
  x.sum += x.C[i];
  x.cmax = *max_element(x.C.begin(), x.C.end());
}
// comparacao lexicografica (cmax, soma dos C_i)
inline bool better(int c1, long long s1, int c2, long long s2) {
  return c1 < c2 || (c1 == c2 && s1 < s2);
}

// maior C excluindo as maquinas a e b
struct Top {
  vector<int> ord;
  void build(const Sol& x) {
    ord.resize(m);
    iota(ord.begin(), ord.end(), 0);
    sort(ord.begin(), ord.end(), [&](int u, int v) { return x.C[u] > x.C[v]; });
  }
  int maxEx(const Sol& x, int a, int b) const {
    for (int idx : ord)
      if (idx != a && idx != b) return x.C[idx];
    return 0;
  }
};

// ---------- construtivo guloso ----------
Sol greedy() {
  Sol x;
  x.seq.assign(m, {});
  x.C.assign(m, 0);
  vector<int> jobs(n);
  iota(jobs.begin(), jobs.end(), 0);
  shuffle(jobs.begin(), jobs.end(), rng);
  for (int j : jobs) {
    int bi = -1, bc = INT_MAX;
    for (int i = 0; i < m; i++) {
      int c = x.C[i] + p(i, j) + (x.seq[i].empty() ? 0 : s(i, x.seq[i].back(), j));
      if (c < bc) bc = c, bi = i;
    }
    x.seq[bi].push_back(j);
    x.C[bi] = bc;
  }
  refresh(x);
  return x;
}

// ---------- vizinhancas ----------
// retorna true se aplicou movimento que melhora (cmax,soma)
struct Cand {
  int c = INT_MAX;
  long long sm = LLONG_MAX;
  int type = -1, a = 0, b = 0, r = 0, q = 0;
  void upd(int c2, long long s2, int t, int a2, int b2, int r2, int q2) {
    if (better(c2, s2, c, sm)) c = c2, sm = s2, type = t, a = a2, b = b2, r = r2, q = q2;
  }
};

// remocao de 1 tarefa da posicao r da maquina a: novo C
inline int remCost(const Sol& x, int a, int r) {
  const auto& q = x.seq[a];
  int L = q.size(), j = q[r];
  int c = x.C[a] - p(a, j);
  int pr = r > 0 ? q[r - 1] : -1, su = r < L - 1 ? q[r + 1] : -1;
  if (pr >= 0) c -= s(a, pr, j);
  if (su >= 0) c -= s(a, j, su);
  if (pr >= 0 && su >= 0) c += s(a, pr, su);
  return c;
}

bool nbRealoc(Sol& x) {  // Realocacao(1) inter-maquinas
  Top tp;
  tp.build(x);
  Cand best;
  for (int a = 0; a < m; a++)
    for (int r = 0; r < (int)x.seq[a].size(); r++) {
      int j = x.seq[a][r];
      int ca = remCost(x, a, r);
      for (int b = 0; b < m; b++) {
        if (b == a) continue;
        int mo = tp.maxEx(x, a, b);
        int Lb = x.seq[b].size();
        for (int q = 0; q <= Lb; q++) {
          int pr = q > 0 ? x.seq[b][q - 1] : -1, su = q < Lb ? x.seq[b][q] : -1;
          int cb = x.C[b] + p(b, j);
          if (pr >= 0) cb += s(b, pr, j);
          if (su >= 0) cb += s(b, j, su);
          if (pr >= 0 && su >= 0) cb -= s(b, pr, su);
          int nc = max(mo, max(ca, cb));
          long long ns = x.sum - x.C[a] - x.C[b] + ca + cb;
          best.upd(nc, ns, 0, a, b, r, q);
        }
      }
    }
  if (best.type < 0 || !better(best.c, best.sm, x.cmax, x.sum)) return false;
  int j = x.seq[best.a][best.r];
  x.seq[best.a].erase(x.seq[best.a].begin() + best.r);
  x.seq[best.b].insert(x.seq[best.b].begin() + best.q, j);
  recomp(x, best.a);
  recomp(x, best.b);
  return true;
}

bool nbSwap11(Sol& x) {  // Troca(1,1) inter-maquinas
  Top tp;
  tp.build(x);
  Cand best;
  for (int a = 0; a < m; a++)
    for (int b = a + 1; b < m; b++) {
      int mo = tp.maxEx(x, a, b);
      int La = x.seq[a].size(), Lb = x.seq[b].size();
      for (int r = 0; r < La; r++) {
        int u = x.seq[a][r];
        int pra = r > 0 ? x.seq[a][r - 1] : -1, sua = r < La - 1 ? x.seq[a][r + 1] : -1;
        for (int q = 0; q < Lb; q++) {
          int v = x.seq[b][q];
          int prb = q > 0 ? x.seq[b][q - 1] : -1, sub = q < Lb - 1 ? x.seq[b][q + 1] : -1;
          int ca = x.C[a] - p(a, u) + p(a, v);
          if (pra >= 0) ca += s(a, pra, v) - s(a, pra, u);
          if (sua >= 0) ca += s(a, v, sua) - s(a, u, sua);
          int cb = x.C[b] - p(b, v) + p(b, u);
          if (prb >= 0) cb += s(b, prb, u) - s(b, prb, v);
          if (sub >= 0) cb += s(b, u, sub) - s(b, v, sub);
          int nc = max(mo, max(ca, cb));
          long long ns = x.sum - x.C[a] - x.C[b] + ca + cb;
          best.upd(nc, ns, 1, a, b, r, q);
        }
      }
    }
  if (best.type < 0 || !better(best.c, best.sm, x.cmax, x.sum)) return false;
  swap(x.seq[best.a][best.r], x.seq[best.b][best.q]);
  recomp(x, best.a);
  recomp(x, best.b);
  return true;
}

bool nbSwap21(Sol& x) {  // Troca(2,1): dois consecutivos de a por um de b
  Top tp;
  tp.build(x);
  Cand best;
  for (int a = 0; a < m; a++)
    for (int b = 0; b < m; b++) {
      if (a == b) continue;
      int mo = tp.maxEx(x, a, b);
      int La = x.seq[a].size(), Lb = x.seq[b].size();
      for (int r = 0; r + 1 < La; r++) {
        int x1 = x.seq[a][r], x2 = x.seq[a][r + 1];
        int pra = r > 0 ? x.seq[a][r - 1] : -1, sua = r + 2 < La ? x.seq[a][r + 2] : -1;
        for (int q = 0; q < Lb; q++) {
          int y = x.seq[b][q];
          int prb = q > 0 ? x.seq[b][q - 1] : -1, sub = q < Lb - 1 ? x.seq[b][q + 1] : -1;
          int ca = x.C[a] - p(a, x1) - p(a, x2) - s(a, x1, x2) + p(a, y);
          if (pra >= 0) ca += s(a, pra, y) - s(a, pra, x1);
          if (sua >= 0) ca += s(a, y, sua) - s(a, x2, sua);
          int cb = x.C[b] - p(b, y) + p(b, x1) + p(b, x2) + s(b, x1, x2);
          if (prb >= 0) cb += s(b, prb, x1) - s(b, prb, y);
          if (sub >= 0) cb += s(b, x2, sub) - s(b, y, sub);
          int nc = max(mo, max(ca, cb));
          long long ns = x.sum - x.C[a] - x.C[b] + ca + cb;
          best.upd(nc, ns, 2, a, b, r, q);
        }
      }
    }
  if (best.type < 0 || !better(best.c, best.sm, x.cmax, x.sum)) return false;
  int x1 = x.seq[best.a][best.r], x2 = x.seq[best.a][best.r + 1], y = x.seq[best.b][best.q];
  auto& A = x.seq[best.a];
  A.erase(A.begin() + best.r, A.begin() + best.r + 2);
  A.insert(A.begin() + best.r, y);
  auto& B = x.seq[best.b];
  B[best.q] = x1;
  B.insert(B.begin() + best.q + 1, x2);
  recomp(x, best.a);
  recomp(x, best.b);
  return true;
}

// intra-maquina: tipo 0 = Or-opt, 1 = Or-opt2, 2 = Troca
bool nbIntra(Sol& x, int type) {
  Top tp;
  tp.build(x);
  long long bs = x.sum;
  int bc = x.cmax, bi = -1;
  vector<int> bestq, tmp;
  for (int i = 0; i < m; i++) {
    const auto& q = x.seq[i];
    int L = q.size();
    int mo = tp.maxEx(x, i, i);
    auto test = [&](const vector<int>& cand) {
      int c = calcC(i, cand);
      int nc = max(mo, c);
      long long ns = x.sum - x.C[i] + c;
      if (better(nc, ns, bc, bs)) bc = nc, bs = ns, bi = i, bestq = cand;
    };
    if (type == 0) {
      for (int r = 0; r < L; r++) {
        tmp = q;
        int j = tmp[r];
        tmp.erase(tmp.begin() + r);
        for (int pos = 0; pos <= L - 1; pos++) {
          if (pos == r) continue;
          vector<int> c2 = tmp;
          c2.insert(c2.begin() + pos, j);
          test(c2);
        }
      }
    } else if (type == 1) {
      for (int r = 0; r + 1 < L; r++) {
        tmp = q;
        int j1 = tmp[r], j2 = tmp[r + 1];
        tmp.erase(tmp.begin() + r, tmp.begin() + r + 2);
        for (int pos = 0; pos <= L - 2; pos++) {
          if (pos == r) continue;
          vector<int> c2 = tmp;
          c2.insert(c2.begin() + pos, j2);
          c2.insert(c2.begin() + pos, j1);
          test(c2);
        }
      }
    } else {
      for (int r = 0; r < L; r++)
        for (int t = r + 1; t < L; t++) {
          vector<int> c2 = q;
          swap(c2[r], c2[t]);
          test(c2);
        }
    }
  }
  if (bi < 0) return false;
  x.seq[bi] = bestq;
  recomp(x, bi);
  return true;
}

bool applyNb(Sol& x, int k) {
  switch (k) {
    case 0: return nbRealoc(x);
    case 1: return nbSwap11(x);
    case 2: return nbSwap21(x);
    case 3: return nbIntra(x, 0);
    case 4: return nbIntra(x, 1);
    default: return nbIntra(x, 2);
  }
}
const int NNB = 6;

void rvnd(Sol& x, bool randomOrder) {
  vector<int> lv(NNB);
  iota(lv.begin(), lv.end(), 0);
  if (!randomOrder) {  // VND de ordem fixa
    int k = 0;
    while (k < NNB) {
      if (applyNb(x, k)) k = 0; else k++;
    }
    return;
  }
  vector<int> L = lv;
  while (!L.empty()) {
    int pos = rnd(L.size());
    int k = L[pos];
    if (applyNb(x, k)) L = lv;
    else L.erase(L.begin() + pos);
  }
}

// ---------- perturbacao ----------
void perturb(Sol& x, int k) {
  for (int t = 0; t < k; t++) {
    int a = rnd(m), b = rnd(m);
    int tries = 0;
    while ((x.seq[a].empty() || b == a) && tries++ < 50) a = rnd(m), b = rnd(m);
    if (x.seq[a].empty() || a == b) continue;
    if (rnd(2) == 0) {  // Realocacao
      int r = rnd(x.seq[a].size());
      int j = x.seq[a][r];
      x.seq[a].erase(x.seq[a].begin() + r);
      int q = rnd(x.seq[b].size() + 1);
      x.seq[b].insert(x.seq[b].begin() + q, j);
    } else if (!x.seq[b].empty()) {  // Troca(1,1)
      int r = rnd(x.seq[a].size()), q = rnd(x.seq[b].size());
      swap(x.seq[a][r], x.seq[b][q]);
    }
  }
  refresh(x);
}

double elapsed(Clock::time_point t0) {
  return chrono::duration<double>(Clock::now() - t0).count();
}

// ---------- SA ----------
double SA_T0F = 0.0005, SA_TFF = 0.00005;  // valores calibrados (ver artigo)
Sol sa(Sol cur, double tlim, long long& iters) {
  auto t0 = Clock::now();
  auto E = [&](const Sol& z) { return z.cmax + 0.05 * (double)z.sum / m; };
  Sol best = cur;
  double T0 = SA_T0F * E(cur), Tf = SA_TFF * E(cur), T = T0;
  iters = 0;
  while (true) {
    if ((iters & 255) == 0) {
      double f = elapsed(t0) / tlim;
      if (f >= 1.0) break;
      T = T0 * pow(Tf / T0, f);
    }
    iters++;
    int a = rnd(m);
    if (cur.seq[a].empty()) continue;
    int r = rnd(cur.seq[a].size());
    double e0 = E(cur);
    Sol bak_a_b;  // copia leve: guardamos apenas as maquinas afetadas
    int b;
    vector<int> sa_old = cur.seq[a], sb_old;
    int ca_old = cur.C[a], cb_old = 0, cm_old = cur.cmax;
    long long sum_old = cur.sum;
    int kind = rnd(2);
    if (kind == 0) {  // realocacao (inclui intra se b==a)
      b = rnd(m);
      if (b != a) sb_old = cur.seq[b], cb_old = cur.C[b];
      int j = cur.seq[a][r];
      cur.seq[a].erase(cur.seq[a].begin() + r);
      int q = rnd(cur.seq[b].size() + 1);
      cur.seq[b].insert(cur.seq[b].begin() + q, j);
    } else {  // troca
      b = rnd(m);
      if (cur.seq[b].empty()) continue;
      if (b != a) sb_old = cur.seq[b], cb_old = cur.C[b];
      int q = rnd(cur.seq[b].size());
      swap(cur.seq[a][r], cur.seq[b][q]);
    }
    recomp(cur, a);
    if (b != a) recomp(cur, b);
    double d = E(cur) - e0;
    if (d <= 0 || (double)(rng() >> 11) / 9007199254740992.0 < exp(-d / T)) {
      if (better(cur.cmax, cur.sum, best.cmax, best.sum)) best = cur;
    } else {  // desfaz
      cur.seq[a] = sa_old;
      cur.C[a] = ca_old;
      if (b != a) cur.seq[b] = sb_old, cur.C[b] = cb_old;
      cur.sum = sum_old;
      cur.cmax = cm_old;
    }
  }
  return best;
}

int main(int argc, char** argv) {
  if (argc < 5) { fprintf(stderr, "uso\n"); return 1; }
  FILE* f = fopen(argv[1], "r");
  if (!f) { fprintf(stderr, "arquivo\n"); return 1; }
  string method = argv[2];
  unsigned long long seed = stoull(argv[3]);
  double tlim = atof(argv[4]) / 1000.0;
  double pf = argc > 5 ? atof(argv[5]) : 0.10;
  if (argc > 7) { SA_T0F = atof(argv[6]); SA_TFF = atof(argv[7]); }
  if (fscanf(f, "%d %d", &n, &m) != 2) return 1;
  P.resize((size_t)m * n);
  S.resize((size_t)m * n * n);
  for (int i = 0; i < m; i++)
    for (int j = 0; j < n; j++) if (fscanf(f, "%d", &P[i * n + j]) != 1) return 1;
  for (int i = 0; i < m; i++)
    for (int j = 0; j < n; j++)
      for (int k = 0; k < n; k++) if (fscanf(f, "%d", &S[((size_t)i * n + j) * n + k]) != 1) return 1;
  fclose(f);
  rng.seed(seed);
  auto t0 = Clock::now();
  Sol x = greedy();
  long long iters = 0;
  if (method == "GRE") {
  } else if (method == "RVND") {
    rvnd(x, true);
  } else if (method == "ILSRVND" || method == "ILSVND") {
    bool ro = method == "ILSRVND";
    rvnd(x, ro);
    int k = max(1, (int)ceil(pf * n));
    while (elapsed(t0) < tlim) {
      Sol y = x;
      perturb(y, k);
      rvnd(y, ro);
      if (better(y.cmax, y.sum, x.cmax, x.sum)) x = y;
      iters++;
    }
  } else if (method == "SA") {
    x = sa(x, tlim, iters);
  } else {
    fprintf(stderr, "metodo\n");
    return 1;
  }
  // verificacao independente do valor
  int chk = 0;
  vector<int> seen(n, 0);
  for (int i = 0; i < m; i++) {
    chk = max(chk, calcC(i, x.seq[i]));
    for (int j : x.seq[i]) seen[j]++;
  }
  for (int j = 0; j < n; j++) if (seen[j] != 1) { fprintf(stderr, "INVALIDA\n"); return 2; }
  printf("%s %d %lld %.3f\n", method.c_str(), chk, iters, elapsed(t0));
  return 0;
}
