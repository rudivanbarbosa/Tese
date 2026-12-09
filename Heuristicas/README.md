# Heurísticas

Cada pasta contém a implementação em C++ de uma heurística construtiva e as instâncias dos 26 estados (pasta `instancias`). As heurísticas não usam o CPLEX.

- **HMULARP**: heurística para o MULARP (rotas fechadas das MMUs).
- **HMULAORP**: heurística para o MULAORP-15 (rotas abertas das MMUs).

## Compilação e execução

Na pasta da heurística, onde `XX` é a sigla do estado:

```
g++ -O2 -o HMULARP HMULARP.cpp
./HMULARP instancias/XX.txt instancias/nomes-XX.txt --R 60 --distMax 180
```

(e, analogamente, `HMULAORP.cpp` na pasta `HMULAORP`).

Parâmetros opcionais:

- `--R`: raio de atendimento dos mamógrafos fixos (km);
- `--distMax`: distância máxima entre municípios consecutivos na rota de uma MMU (km);
- `--atenderGrandes 0|1`: exige o atendimento integral dos municípios com demanda maior que a capacidade de um mamógrafo (padrão: 1).

Ao final, o programa verifica a solução e imprime `SOLUCAO VIAVEL: todas as restricoes foram satisfeitas` quando todas as restrições são satisfeitas.

## Instâncias resolvidas

As duas heurísticas resolvem as instâncias dos 26 estados: AC, AL, AM, AP, BA, CE, ES, GO, MA, MG, MS, MT, PA, PB, PE, PI, PR, RJ, RN, RO, RR, RS, SC, SE, SP e TO.

Em RJ (Rio de Janeiro) e SP (São Paulo), a solução é inviável com `--atenderGrandes 1`; nesses estados, use `--atenderGrandes 0`.

## Resultados

Os arquivos em `Resultados/Todos_resultados/Resultados_HMULARP` e `Resultados_HMULAORP` foram gerados com a versão atual dos arquivos `.cpp`, com `--R 60 --distMax 180` (e `--atenderGrandes 0` em RJ e SP).
