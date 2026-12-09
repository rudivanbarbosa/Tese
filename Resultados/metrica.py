"""Compara modelos no trade-off cobertura x distância do público-alvo x distância das MMUs."""
import csv, sys, itertools
from collections import defaultdict

UF18 = "AC AM BA CE ES GO MA MG MS MT PA PE PR RJ RN RS SC SP".split()
CRIT = [("cobertura_pct", +1), ("dist_media_publico_km", -1), ("dist_mmu_km", -1)]


def carregar(path, ufs, modelos=None):
    T = defaultdict(dict)
    for r in csv.DictReader(open(path)):
        if r["uf"] in ufs and (modelos is None or r["modelo"] in modelos):
            T[r["uf"]][r["modelo"]] = {k: float(r[k]) for k, _ in CRIT} | {"prov": float(r["cobertura_provavel_pct"])}
    return T


def minmax(T, w):
    """Índice de Desempenho (ID): média nos estados da soma ponderada dos critérios normalizados 0..1 (1 = melhor)."""
    tot = defaultdict(float)
    for uf, mods in T.items():
        for (k, sgn), wk in zip(CRIT, w):
            v = {m: x[k] for m, x in mods.items()}
            lo, hi = min(v.values()), max(v.values())
            for m, x in v.items():
                s = 1.0 if hi == lo else ((x - lo) if sgn > 0 else (hi - x)) / (hi - lo)
                tot[m] += wk * s / len(T)
    return dict(tot)


def topsis(T, w):
    tot = defaultdict(float)
    for uf, mods in T.items():
        dp, dn = defaultdict(float), defaultdict(float)
        for (k, sgn), wk in zip(CRIT, w):
            v = {m: x[k] for m, x in mods.items()}
            nrm = sum(a * a for a in v.values()) ** 0.5 or 1
            z = {m: wk * a / nrm for m, a in v.items()}
            best = max(z.values()) if sgn > 0 else min(z.values())
            worst = min(z.values()) if sgn > 0 else max(z.values())
            for m in z:
                dp[m] += (z[m] - best) ** 2; dn[m] += (z[m] - worst) ** 2
        for m in mods:
            den = dp[m] ** .5 + dn[m] ** .5
            tot[m] += (dn[m] ** .5 / den if den else 1.0) / len(T)
    return dict(tot)


def ranks(T, w):
    """Rank médio ponderado (1 = melhor) — imune a outliers."""
    tot = defaultdict(float)
    for uf, mods in T.items():
        for (k, sgn), wk in zip(CRIT, w):
            v = sorted(mods, key=lambda m: -sgn * mods[m][k])
            for m in mods:  # rank médio para empates
                eq = [i for i, mm in enumerate(v) if mods[mm][k] == mods[m][k]]
                tot[m] -= wk * (sum(eq) / len(eq) + 1) / len(T)
    return dict(tot)


def pareto(T):
    """Fração de estados em que o modelo é não-dominado."""
    nd = defaultdict(int)
    for uf, mods in T.items():
        for m, a in mods.items():
            dom = any(all(sg * b[k] >= sg * a[k] for k, sg in CRIT) and any(sg * b[k] > sg * a[k] for k, sg in CRIT)
                      for mm, b in mods.items() if mm != m)
            nd[m] += not dom
    return nd


def simplex(passo=0.05):
    n = round(1 / passo)
    for i in range(n + 1):
        for j in range(n + 1 - i):
            yield (i / n, j / n, (n - i - j) / n)


# Todos os modelos e heurísticas do CSV entram na comparação (o MULARP-NA não é extraído pelo extrair.py).
EXCLUIR = set()


def remover(T, excl):
    for uf in T:
        for m in list(T[uf]):
            if m in excl:
                del T[uf][m]
    return T


def agregados(path, ufs, m):
    v = [r for r in csv.DictReader(open(path)) if r["modelo"] == m and r["uf"] in ufs]
    f = lambda r, k: float(r[k])
    dem = sum(f(r, "dem_total") for r in v); at = sum(f(r, "atendida") for r in v)
    gaps = [f(r, "gap_final_pct") for r in v if r["gap_final_pct"] not in ("", "None")]
    return dict(cobertura_pct=round(100 * at / dem, 2),
                cobertura_provavel_pct=round(sum(f(r, "cobertura_provavel_pct") * f(r, "dem_total") for r in v) / dem, 2),
                dist_media_publico_km=round(sum(f(r, "dist_media_publico_km") * f(r, "atendida") for r in v) / at, 2),
                dist_mmu_km_total=round(sum(f(r, "dist_mmu_km") for r in v)),
                gap_medio_pct=round(sum(gaps) / len(gaps), 2) if gaps else 0.0)


def ranking(path, ufs, excl):
    T = remover(carregar(path, ufs), excl)
    W = (1 / 3, 1 / 3, 1 / 3)
    idg, top, rk, nd = minmax(T, W), topsis(T, W), ranks(T, W), pareto(T)
    ws = list(simplex()); win = defaultdict(int)
    for w in ws:
        s = minmax(T, w); win[max(s, key=s.get)] += 1
    vit = defaultdict(int)
    for uf in T:
        s = minmax({uf: T[uf]}, W); vit[max(s, key=s.get)] += 1
    linhas = []
    for m in sorted(idg, key=lambda m: -idg[m]):
        linhas.append(dict(modelo=m, ID=round(idg[m], 4), TOPSIS=round(top[m], 4), rank_medio=round(-rk[m], 2),
                           estados_nao_dominado=nd[m], estados_vencidos=vit[m],
                           pct_pesos_em_1o=round(100 * win[m] / len(ws), 1), **agregados(path, ufs, m)))
    return T, linhas


def tabela_tex(linhas, n_uf, saida):
    L = [r"\begin{table}[htbp]", r"\centering",
         r"\caption{Comparação dos modelos e heurísticas nos %d estados: cobertura, distância do público-alvo e distância das MMUs.}" % n_uf,
         r"\label{tab:comparacao-modelos}", r"\begin{tabular}{lrrrrrr}", r"\toprule",
         r"Modelo & Cobertura (\%) & Dist. público (km) & Dist. MMUs (km) & Rank médio & Não-dominado & ID \\", r"\midrule"]
    for r in linhas:
        km = f"{r['dist_mmu_km_total']:,}".replace(",", ".")
        br = lambda x, n: f"{x:.{n}f}".replace(".", ",")
        L.append(f"{r['modelo']} & {br(r['cobertura_pct'], 2)} & {br(r['dist_media_publico_km'], 2)} & {km} & "
                 f"{br(r['rank_medio'], 2)} & {r['estados_nao_dominado']}/{n_uf} & {br(r['ID'], 3)} \\\\")
    L += [r"\bottomrule", r"\end{tabular}", r"\end{table}"]
    open(saida, "w").write("\n".join(L) + "\n")


if __name__ == "__main__":
    # Uso: python3 metrica.py dados-por-estado.csv
    path = sys.argv[1]
    _, linhas = ranking(path, UF18, EXCLUIR)
    with open("ranking-modelos.csv", "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(linhas[0])); w.writeheader(); w.writerows(linhas)
    tabela_tex(linhas, len(UF18), "tabela-ranking.tex")
    print(f"{'modelo':12} {'ID':>6} {'TOPSIS':>7} {'rank':>6} {'Pareto':>7} {'venc':>5} {'%1o':>6} {'cob%':>6} {'kmPub':>6} {'kmMMU':>7} {'gap':>5}")
    for r in linhas:
        print(f"{r['modelo']:12} {r['ID']:6.3f} {r['TOPSIS']:7.3f} {r['rank_medio']:6.2f} {r['estados_nao_dominado']:4d}/18 "
              f"{r['estados_vencidos']:5d} {r['pct_pesos_em_1o']:5.1f}% {r['cobertura_pct']:6.2f} {r['dist_media_publico_km']:6.2f} "
              f"{r['dist_mmu_km_total']:7d} {r['gap_medio_pct']:5.2f}")
    print("\nVencedor por pesos (wCobertura, wPúblico, wMMU):")
    T = remover(carregar(path, UF18), EXCLUIR)
    for w in [(1, 0, 0), (0, 1, 0), (0, 0, 1), (.5, .25, .25), (.25, .5, .25), (.25, .25, .5), (.6, .3, .1), (.4, .4, .2)]:
        s = minmax(T, w); o = sorted(s, key=lambda m: -s[m])
        print(f"  {w}: {o[0]} ({s[o[0]]:.3f}), 2º {o[1]} ({s[o[1]]:.3f})")
    venc = linhas[0]["modelo"]; regioes = defaultdict(list)
    for w in simplex():
        s = minmax(T, w); b = max(s, key=s.get)
        if b != venc:
            regioes[b].append(w)
    print(f"\nCombinações de pesos em que {venc} não fica em 1º:")
    for m, ws in regioes.items():
        print(f"  {m}: {len(ws)} | wC {min(w[0] for w in ws):.2f}-{max(w[0] for w in ws):.2f}"
              f" | wd {min(w[1] for w in ws):.2f}-{max(w[1] for w in ws):.2f}"
              f" | wl {min(w[2] for w in ws):.2f}-{max(w[2] for w in ws):.2f}")
