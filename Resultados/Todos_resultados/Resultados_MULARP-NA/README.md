# Gráfico MULARP-NA

O script `grafico.py` lê o arquivo `dados.xlsx` e gera o gráfico `MULARP-NA.png` com a cobertura esperada e a cobertura máxima para cada número de novos mamógrafos adquiridos.

O `dados.xlsx` precisa estar na mesma pasta que o `grafico.py`, e o PNG é salvo nessa mesma pasta.

## Dependências

- Python 3.9 ou mais recente
- Bibliotecas: `pandas`, `matplotlib` e `openpyxl`. O `openpyxl` é o que permite ao pandas ler arquivos `.xlsx`.

---

## Linux (Ubuntu/Debian)

### 1. Instalar as dependências

```bash
sudo apt install python3 python3-pandas python3-matplotlib python3-openpyxl
```

### 2. Rodar

```bash
cd caminho/para/resultados-MULARP-NA
python3 grafico.py
```

---

## Windows

### 1. Instalar o Python

1. Baixe o instalador em <https://www.python.org/downloads/>.
2. Na primeira tela do instalador, marque **"Add python.exe to PATH"** e clique em **Install Now**.
3. Abra um **novo** Prompt de Comando (`cmd`) ou PowerShell e confira a instalação:

   ```bat
   py --version
   ```

### 2. Instalar as dependências

```bat
py -m pip install pandas matplotlib openpyxl
```

### 3. Rodar

```bat
cd caminho\para\resultados-MULARP-NA
py grafico.py
```

---

## Resultado

Ao terminar, o script:

1. salva `MULARP-NA.png` (300 dpi) na pasta;
2. abre uma janela com o gráfico. Feche a janela para o script terminar.

## Problemas comuns

| Erro | Causa e solução |
|---|---|
| `ModuleNotFoundError: No module named 'pandas'` (ou `matplotlib`, `openpyxl`) | As bibliotecas não estão instaladas. Refaça o passo de instalação. |
| `FileNotFoundError: ... dados.xlsx` | O `dados.xlsx` não está na mesma pasta que o `grafico.py`. |
| `externally-managed-environment` (Linux) | Instale as bibliotecas com `sudo apt install`, como mostrado acima, e não com `pip install`. |
| `'py' não é reconhecido como um comando` (Windows) | O Python não foi instalado ou não está no PATH. Reinstale marcando "Add python.exe to PATH". |
| A janela do gráfico não abre (servidor sem interface gráfica) | O PNG é salvo do mesmo jeito. Ignore o aviso `FigureCanvasAgg is non-interactive`. |
