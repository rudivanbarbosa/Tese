import os

import pandas as pd
import matplotlib.pyplot as plt
from matplotlib import font_manager
from matplotlib.ticker import FuncFormatter, MultipleLocator

# Pasta onde este script está (dados.xlsx e o PNG ficam nela)
pasta = os.path.dirname(os.path.abspath(__file__))

# Caminho do arquivo Excel
caminho_arquivo = os.path.join(pasta, "dados.xlsx")

# Leitura do Excel (a primeira linha é o cabeçalho)
dados = pd.read_excel(caminho_arquivo)

# Definição das colunas
y_min = dados.iloc[:, 0]  # Cobertura esperada
y_max = dados.iloc[:, 1]  # Cobertura máxima
x = dados.iloc[:, 2]      # Novos mamógrafos

# Demanda total do estado (lida do arquivo de resultados)
with open(os.path.join(pasta, "resultadosES-MULARP-NA-0.txt"), encoding="utf-8", errors="ignore") as f:
    for linha in f:
        if linha.startswith("Demanda total do estado:"):
            demanda_total = float(linha.split(":")[1])
            break

# Coberturas em % da demanda total
pct_min = y_min / demanda_total * 100
pct_max = y_max / demanda_total * 100

# Cores e fonte
AZUL = "#257de0"     # Cobertura esperada
LARANJA = "#f47230"  # Cobertura máxima
FAIXA = "#cce3fd"    # Intervalo entre as duas
TEXTO = "#191919"
TEXTO2 = "#666666"
GRADE = "#e6e6e6"

fonte = next(
    (f for f in ["Inter", "Lato", "Arial", "DejaVu Sans"]
     if any(f == fe.name for fe in font_manager.fontManager.ttflist)),
    "DejaVu Sans",
)
plt.rcParams.update({"font.family": fonte, "font.size": 10})

# Criação do gráfico
fig, ax = plt.subplots(figsize=(8, 4.8))

# Faixa entre a cobertura esperada e a máxima
ax.fill_between(x, pct_min, pct_max, color=FAIXA, linewidth=0, zorder=2,
                label="Intervalo entre as duas")

# Linha da cobertura máxima
ax.plot(x, pct_max, color=LARANJA, lw=2, marker="o", ms=5,
        mec="white", mew=1, zorder=4, label="Cobertura máxima")

# Linha da cobertura esperada
ax.plot(x, pct_min, color=AZUL, lw=2, marker="o", ms=5,
        mec="white", mew=1, zorder=5, label="Cobertura esperada")

# Linha de 100% da demanda
ax.axhline(100, color=TEXTO2, linestyle=(0, (4, 3)), linewidth=1, zorder=1)

# Eixo X: 0, 2, 4, ..., 20 (último rótulo é 20)
ax.set_xlim(-0.8, 20.8)
ax.set_xticks(range(0, 21, 2))

# Eixo Y: de 60% a 100%, de 5 em 5
ax.set_ylim(60, 103)
ax.yaxis.set_major_locator(MultipleLocator(5))
ax.yaxis.set_major_formatter(FuncFormatter(lambda v, _: f"{v:.0f}%"))

# Aparência: só a linha de base e uma grade horizontal clara
for lado in ["top", "right", "left"]:
    ax.spines[lado].set_visible(False)
ax.spines["bottom"].set_color("#bdbdbd")
ax.tick_params(colors=TEXTO2, length=0, pad=6)
ax.tick_params(axis="x", length=4, color=GRADE)
ax.grid(axis="y", color=GRADE, linewidth=0.8)
ax.set_axisbelow(True)

# Rótulos
ax.set_xlabel("Novos mamógrafos adquiridos", color=TEXTO2)
ax.set_ylabel("Parcela da demanda atendida", color=TEXTO2)

# Legenda
leg = ax.legend(loc="lower right", fontsize=9)
leg.get_frame().set_edgecolor(GRADE)

# Salvar a figura
plt.savefig(os.path.join(pasta, "MULARP-NA.png"), dpi=300, bbox_inches="tight")

# Exibir o gráfico
plt.show()
