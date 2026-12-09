# Modelos MULARP

Cada pasta contém a implementação em C++ de um modelo exato, usando IBM ILOG Concert Technology com o CPLEX 20.1.0, o seu Makefile e as instâncias dos estados resolvidos com ele (pasta `instancias`).

- **MULAORP, MULAORP-1, ..., MULAORP-15**: variantes com rotas abertas das MMUs.
- **MULARP**: modelo com rotas fechadas das MMUs (a MMU retorna ao município-sede).
- **MULARP-NA**: MULARP com a instalação de `L` novos mamógrafos fixos (parâmetro `--L`).

## Execução de uma instância

Na pasta do modelo, onde `XX` é a sigla do estado:

```
make
./run instancias/XX.txt instancias/nomes-XX.txt --R 60 --distMax 180
```

No MULARP-NA, o número de novos mamógrafos é informado com `--L`:

```
./run instancias/CE.txt instancias/nomes-CE.txt --R 60 --distMax 180 --L 10
```

O caminho do CPLEX está definido na variável `ILOG` do Makefile (`/opt/ibm/ILOG/CPLEX_Studio201`).

## Instâncias resolvidas por cada modelo

### Maximização da cobertura

Os modelos MULAORP, MULAORP-1, MULAORP-2, MULAORP-3, MULAORP-4, MULAORP-6, MULAORP-7, MULAORP-9, MULAORP-10, MULAORP-11, MULAORP-12, MULAORP-14, MULAORP-15 e MULARP resolvem as seguintes instâncias:

- AC (Acre)
- AM (Amazonas)
- BA (Bahia)
- CE (Ceará)
- ES (Espírito Santo)
- GO (Goiás)
- MA (Maranhão)
- MG (Minas Gerais)
- MS (Mato Grosso do Sul)
- MT (Mato Grosso)
- PA (Pará)
- PE (Pernambuco)
- PR (Paraná)
- RJ (Rio de Janeiro)
- RN (Rio Grande do Norte)
- RS (Rio Grande do Sul)
- SC (Santa Catarina)
- SP (São Paulo)

Nos modelos MULAORP-4, MULAORP-7, MULAORP-10, MULAORP-12, MULAORP-15 e MULARP, o objetivo é o número esperado de exames (cobertura provável); nos demais, é o número de exames.

O MULARP-NA resolve apenas a instância CE (Ceará), com `L` = 1, 2, ..., 50.

### Minimização da distância

Os modelos MULAORP-5, MULAORP-8 e MULAORP-13 resolvem as seguintes instâncias:

- AL (Alagoas)
- AP (Amapá)
- PB (Paraíba)
- PI (Piauí)
- RO (Rondônia)
- RR (Roraima)
- SE (Sergipe)
- TO (Tocantins)
