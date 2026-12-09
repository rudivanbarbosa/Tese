# Tese de doutorado: dados, modelos, heurísticas e resultados

Este repositório reúne os dados, as implementações e os resultados computacionais da tese de doutorado sobre a localização de mamógrafos fixos e o roteamento de unidades móveis de mamografia (MMUs) nos estados brasileiros. Abordagens incluídas:

- MULAORP, MULAORP-1, ..., MULAORP-15 (rotas abertas das MMUs);
- MULARP (rotas fechadas das MMUs);
- MULARP-NA (MULARP com `L` novos mamógrafos, no Ceará);
- heurísticas HMULARP e HMULAORP (26 estados).

## Organização

```
Municipios_sede_MMUs.pdf            municípios candidatos a sede de MMUs nos 26 estados
Dados_mamografos_fixos/             mamógrafos fixos do SUS (CNES/DATASUS, jan/2023)
  Todos_estados.pdf                   total por estado
  Detalhes_estados/<Estado>.pdf       total por município
Modelos_MULARP/                     modelos exatos (C++ com CPLEX 20.1.0) e instâncias; ver README.md da pasta
Heuristicas/                        heurísticas HMULARP e HMULAORP e instâncias; ver README.md da pasta
Resultados/
  Todos_resultados/Resultados_<modelo>/Resultados-<UF>-<modelo>.txt   arquivos de saída de cada execução
  resultados_maximizacao_cobertura.pdf          objetivo, demanda atendida, relaxação linear, gap e tempo
                                                (variantes MULAORP, MULARP e MULARP-NA)
  resultados_minimizacao_distancia.pdf          MULAORP-5, MULAORP-8 e MULAORP-13
  distancias_medias_maximizacao_cobertura.pdf   distâncias médias do público-alvo e das MMUs (14 formulações)
  distancias_medias_minimizacao_distancia.pdf   idem, para as formulações de minimização da distância
  resultados_heuristicas.pdf                    HMULARP e HMULAORP nos 26 estados e comparação com MULARP e MULAORP-15
  extrair.py, metrica.py                        scripts de extração e de comparação dos modelos
  es-3/, es-14/                                 mapas (PNG e KML) das soluções do MULAORP-3 e do MULAORP-14 no Espírito Santo
Relaxacao_linear/
  Relaxacao_linear_<modelo>/LP-<UF>-<modelo>.txt   logs do CPLEX da relaxação linear
  resultados_relaxacao_linear.pdf                  relaxação linear x melhor solução de cada formulação
Taxas_de_probabilidade/
  MULAORP-4_taxas/                  MULAORP-4 com a taxa de redução da probabilidade como parâmetro
  Taxa_20/, Taxa_28/, Taxa_36/      arquivos de saída com as taxas de 20%, 28% e 36% a cada 60 km
  MULAORP-4_taxas_probabilidade.pdf
```

Em `Resultados_MULARP-NA`, o sufixo `-L` do nome do arquivo é o número de novos mamógrafos, e `dados.csv` resume a cobertura provável e a cobertura máxima para cada `L`.

## Extração das métricas e comparação dos modelos

Na pasta `Resultados`:

```
python3 extrair.py dados-por-estado.csv
python3 metrica.py dados-por-estado.csv
```

Os dois scripts trabalham com todos os modelos de maximização da cobertura da tese: as variantes MULAORP, o MULARP e as heurísticas HMULARP e HMULAORP. Ficam de fora o MULARP-NA (varredura de `L` só no Ceará, resumida em `Resultados_MULARP-NA/dados.csv`) e o MULAORP-5, o MULAORP-8 e o MULAORP-13 (minimização da distância, em outros estados).

O `extrair.py` calcula, para cada modelo e estado, a cobertura, a cobertura provável, a distância média percorrida pelo público-alvo e a distância percorrida pelas MMUs. O `metrica.py` compara os modelos nesses três critérios (índice de desempenho, TOPSIS, rank médio e dominância de Pareto) e grava `ranking-modelos.csv` e `tabela-ranking.tex`. Ambos usam apenas a biblioteca padrão do Python 3.
