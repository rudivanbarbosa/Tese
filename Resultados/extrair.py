"""Extrai, para cada (modelo, estado), cobertura, distância do público-alvo e distância das MMUs.

  - cobertura usa os totais reportados pelo próprio solver quando existem;
  - distância do público-alvo é a média ponderada (exames x km) sobre as alocações impressas.

Uso: python3 extrair.py [saida.csv] [--resultados PASTA] [--instancias PASTA]

Por padrão, entram as variantes de maximização da cobertura (MULAORP, MULAORP-1, ..., MULAORP-15), o MULARP
e as heurísticas HMULARP e HMULAORP.
"""
import argparse, csv, os, re, sys, glob

# caminhos relativos à pasta deste script
AQUI = os.path.dirname(os.path.abspath(__file__))
RES = os.path.join(AQUI, "Todos_resultados")
# instâncias dos 26 estados (idênticas às das pastas instancias de cada modelo)
INST = os.path.join(AQUI, "..", "Heuristicas", "HMULARP", "instancias")
FATOR = 0.28 / 60  # decaimento do MULARP: p(d) = 1 - FATOR*d


def ler_instancia(uf):
    tok = open(os.path.join(INST, f"{uf}.txt")).read().split()
    n = int(tok[0]); pos = 3 + 3 * n  # n, cap, p, sedes, depot, r
    dem = [float(x) for x in tok[pos:pos + n]]; pos += n
    d = [[float(x) for x in tok[pos + i * n: pos + (i + 1) * n]] for i in range(n)]
    nomes = [l.strip() for l in open(os.path.join(INST, f"nomes-{uf}.txt"), encoding="utf-8", newline="\n") if l.strip()]
    assert len(nomes) == n, (uf, len(nomes), n)
    return {nm: k for k, nm in enumerate(nomes)}, dem, d


NUM = r"(-?\d+(?:\.\d+)?(?:e[+-]?\d+)?)"
re_fixo = re.compile(r"^(.+?) tem " + NUM + r" mamografos")
re_cidade = re.compile(r"^\s*(.+?)\s*\(" + NUM + r"(?:/" + NUM + r")?\)\s*$")
re_hcidade = re.compile(r"^\s+(.+?):\s*" + NUM + r"/" + NUM + r" exames")
# "A carreta do municipio X faz" (modelos) ou "A MMU k do municipio X faz" (heurísticas)
re_carreta = re.compile(r"^A (?:carreta|MMU(?: (\d+))?) d[ao] (?:cidade|municipio) (.+?) faz")
re_dist_dep = re.compile(r"^Dist[aâ]ncia da rota realizada pela MMU(?: (\d+))? d[ao] (?:deposito|sede de MMUs) (.+?): " + NUM)
re_dist_int = re.compile(r"^Dist[aâ]ncia da rota da MMU: " + NUM)
re_dist_tot = re.compile(r"^Dist[aâ]ncia total(?: das rotas| todas as MMUs)?: " + NUM)
re_hmmu = re.compile(r"^MMU de (.+?):\s*$")
re_hdist = re.compile(r"^Dist[aâ]ncia: " + NUM + " km")
re_gap = re.compile(r"(\d+\.\d+)%\s*$")
re_tempo = re.compile(r"^Total \(root\+branch&cut\) =\s*" + NUM)
re_rep = re.compile(r"^(Demanda atendida|Demanda provavelmente atendida|Demanda maxima possivel de atender|"
                    r"Capacidade de atendimento|Demanda atendida pelos mamografos fixos|Demanda atendida pelas MMUs)"
                    r" = " + NUM)
re_hrep = re.compile(r"^Cobertura (possivel|provavel de) " + NUM)


def parse(path, idx, dem, d):
    fixo, mmu = [], []  # (sede/deposito, cidade, exames)
    dist_mmu, rep = {}, {}
    modo = sede = dep = dk = None
    iniciado = False
    gap, tempo = None, 0.0
    for raw in open(path, encoding="utf-8", errors="replace", newline="\n"):
        l = raw.replace("\r", "").rstrip("\n")
        s = l.strip()
        if m := re_tempo.match(s):
            tempo += float(m.group(1)); continue
        if s.startswith("Demanda total do estado") or s.startswith("Cobertura possivel") or re_fixo.match(s):
            iniciado = True
        if not iniciado:
            if (m := re_gap.search(s)) and s[:1] in "* 0123456789":
                gap = float(m.group(1))
            continue
        if m := re_rep.match(s):
            rep[m.group(1)] = float(m.group(2)); continue
        if m := re_hrep.match(s):
            rep["Cobertura " + m.group(1)] = float(m.group(2)); continue
        if m := re_dist_tot.match(s):
            rep["dist_total"] = float(m.group(1)); continue
        if m := re_fixo.match(s):
            modo, sede = "fixo", m.group(1).strip(); continue
        if m := re_carreta.match(s):
            modo, dep = "mmu", m.group(2).strip(); dk = (dep, m.group(1) or "1"); continue
        if m := re_hmmu.match(s):
            modo, dep = None, m.group(1).strip(); dk = (dep, "1"); continue
        if s.startswith("Municipios atendidos"):
            modo = "hmmu"; continue
        if m := re_dist_dep.match(s):
            dist_mmu[(m.group(2).strip(), m.group(1) or "1")] = float(m.group(3)); continue
        if m := re_dist_int.match(s):
            dist_mmu[dk] = float(m.group(1)); continue
        if (m := re_hdist.match(s)) and dep:
            dist_mmu.setdefault(dk, float(m.group(1))); continue
        if s.lower().startswith("taxa de utilizacao") and modo in ("fixo", "mmu"):
            modo = None; continue
        if s.startswith("---"):
            if modo == "hmmu": modo = None
            continue
        if modo == "hmmu" and (m := re_hcidade.match(l)):
            mmu.append((dep, m.group(1).strip(), float(m.group(2)))); continue
        if modo in ("fixo", "mmu") and (m := re_cidade.match(l)):
            (fixo if modo == "fixo" else mmu).append(
                (sede if modo == "fixo" else dep, m.group(1).strip(), float(m.group(2))))
    if not fixo and not mmu:
        return None
    falt = {nm for a, c, _ in fixo + mmu for nm in (a, c) if nm not in idx}
    if falt:
        raise ValueError(f"nomes nao encontrados em {path}: {falt}")

    total = sum(dem)
    imp_fixo = sum(q for *_, q in fixo)
    imp_mmu = sum(q for *_, q in mmu)
    pkm = sum(q * d[idx[s]][idx[c]] for s, c, q in fixo)
    pfix = sum(q * max(0.0, 1 - FATOR * d[idx[s]][idx[c]]) for s, c, q in fixo)
    acima60 = sum(q for s, c, q in fixo if d[idx[s]][idx[c]] > 60)

    # totais do solver (fonte de verdade quando existem)
    atendida = rep.get("Demanda atendida", rep.get("Demanda maxima possivel de atender", rep.get("Cobertura possivel")))
    at_mmu = rep.get("Demanda atendida pelas MMUs")
    if atendida is None:
        atendida = imp_fixo + imp_mmu
    if at_mmu is None:
        at_mmu = imp_mmu
    at_fixo = atendida - at_mmu
    km_mmu = rep.get("dist_total", sum(dist_mmu.values()))

    media_fixo = pkm / imp_fixo if imp_fixo else 0.0
    prob_fixo = pfix / imp_fixo if imp_fixo else 0.0
    return dict(
        dem_total=total,
        atendida=atendida, atendida_fixos=at_fixo, atendida_mmu=at_mmu,
        cobertura_pct=100 * atendida / total,
        # cobertura provável com o mesmo decaimento para todos os modelos
        cobertura_provavel_pct=100 * (at_fixo * prob_fixo + at_mmu) / total,
        dist_media_publico_km=media_fixo * at_fixo / atendida,  # km médio por exame atendido (MMU = 0 km)
        dist_media_fixos_km=media_fixo,
        dist_max_publico_km=max((d[idx[s]][idx[c]] for s, c, q in fixo if q > 0), default=0),
        pct_fixos_acima_60km=100 * acima60 / imp_fixo if imp_fixo else 0.0,
        dist_mmu_km=km_mmu,
        km_mmu_por_mil_exames_mmu=1000 * km_mmu / at_mmu if at_mmu else 0.0,
        n_rotas_mmu_ativas=sum(1 for v in dist_mmu.values() if v > 0),
        tempo_s=tempo, gap_final_pct=gap,
        pct_alocacao_impressa=100 * (imp_fixo + imp_mmu) / atendida if atendida else 0.0,
        rep_provavel=rep.get("Demanda provavelmente atendida", rep.get("Cobertura provavel de")),
    )


def main(saida):
    cache, linhas = {}, []
    for pasta in sorted(glob.glob(os.path.join(RES, "Resultados_*"))):
        modelo = os.path.basename(pasta).replace("Resultados_", "")
        # ficam de fora: MULARP-NA (varredura do número de novos mamógrafos, só no Ceará, ver
        # Resultados_MULARP-NA/dados.csv) e MULAORP-5/8/13 (minimização da distância, aplicados a outros
        # estados)
        if modelo == "MULARP-NA" or modelo in ("MULAORP-5", "MULAORP-8", "MULAORP-13"):
            continue
        for f in sorted(glob.glob(os.path.join(pasta, "Resultados-*.txt"))):
            uf = re.search(r"Resultados-([A-Z]{2})-", os.path.basename(f)).group(1)
            if uf not in cache:
                cache[uf] = ler_instancia(uf)
            r = parse(f, *cache[uf])
            if r is None:
                print("sem solucao:", os.path.relpath(f, RES), file=sys.stderr); continue
            linhas.append(dict(modelo=modelo, uf=uf, arquivo=os.path.relpath(f, RES), **r))
    with open(saida, "w", newline="", encoding="utf-8") as fo:
        w = csv.DictWriter(fo, fieldnames=list(linhas[0].keys()))
        w.writeheader(); w.writerows(linhas)
    print(len(linhas), "linhas")


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("saida", nargs="?", default="dados-por-estado.csv", help="CSV de saída")
    ap.add_argument("--resultados", default=RES, help="pasta com as subpastas Resultados_<modelo> (padrão: %(default)s)")
    ap.add_argument("--instancias", default=INST, help="pasta com XX.txt e nomes-XX.txt (padrão: %(default)s)")
    args = ap.parse_args()
    RES, INST = os.path.abspath(args.resultados), os.path.abspath(args.instancias)
    for p in (RES, INST):
        if not os.path.isdir(p):
            sys.exit(f"pasta não encontrada: {p}")
    main(args.saida)
