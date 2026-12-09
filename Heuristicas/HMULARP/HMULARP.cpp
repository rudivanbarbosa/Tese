#include <locale>
#include <algorithm>
#include <iostream>
#include <fstream>
#include <cmath>
#include <vector>
#include <string>
#include <limits>
#include <climits>
#include <iomanip>

using namespace std;

const double TMIN = 0.5;
const double DELTA_MIN = 0.1;
const double EPS = 1e-6;

double atendido_pela_sede(vector<vector<double>> &x, vector<int> &demanda, int i)
{
    double s = 0;
    for (int j = 0; j < (int)demanda.size(); j++)
        s += demanda[j] * x[i][j];
    return s;
}

int calcule_demanda_residual(vector<vector<double>> &x, vector<vector<double>> &w, vector<int> &demanda, int j)
{
    double s = 0;
    for (int i = 0; i < (int)demanda.size(); i++)
        s += demanda[j] * x[i][j];
    for (int k = 0; k < (int)demanda.size(); k++)
        s += demanda[j] * w[j][k];
    return max(0, demanda[j] - (int)llround(s));
}

long long funcao_objetivo(vector<vector<double>> &x, vector<vector<double>> &w, vector<int> &demanda)
{
    double cobertura = 0;
    int n = x.size();
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            cobertura += demanda[j] * x[i][j];
    for (int j = 0; j < n; j++)
        for (int k = 0; k < n; k++)
            cobertura += demanda[j] * w[j][k];
    return llround(cobertura);
}

double funcao_probabilidade(vector<vector<double>> &x, vector<vector<double>> &w, vector<vector<double>> &dist, vector<int> &demanda, vector<int> &sedes, int &R, int &n)
{
    double cobertura_probabilidade = 0;

    vector<vector<double>> delta(n, vector<double>(n, 0));

    const double fatorTempo = 0.28 / 60;
    for (int i = 0; i < n; i++)
    {
        if (sedes[i] != 1)
            continue;

        for (int j = 0; j < n; j++)
        {
            if (dist[i][j] <= R)
            {
                delta[i][j] = (1 - fatorTempo * dist[i][j]) * demanda[j];
            }
        }
    }

    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            cobertura_probabilidade += delta[i][j] * x[i][j];

    for (int j = 0; j < n; j++)
        for (int k = 0; k < n; k++)
            cobertura_probabilidade += demanda[j] * w[j][k];

    return cobertura_probabilidade;
}

bool compareFirstColumn(const pair<int, int> &a, const pair<int, int> &b)
{
    return a.first > b.first;
}

vector<int> vizinhos_elegiveis(int i, vector<vector<double>> &dist, int R, vector<int> &demanda, vector<int> &depositos, int cap)
{
    int n = demanda.size();
    vector<int> viz;
    for (int j = 0; j < n; j++)
    {
        if (j == i)
            continue;
        if (dist[i][j] > R)
            continue;
        if (depositos[j] == 1)
            continue;
        if (demanda[j] > cap)
            continue;
        viz.push_back(j);
    }
    sort(viz.begin(), viz.end(), [&](int a, int b)
         { return dist[i][a] < dist[i][b]; });
    return viz;
}

void atender_vizinhos(int i, vector<vector<double>> &x, vector<vector<double>> &w, vector<int> &y,
                      vector<int> &demanda, vector<vector<double>> &dist, vector<int> &depositos, int cap, int R)
{
    vector<int> viz = vizinhos_elegiveis(i, dist, R, demanda, depositos, cap);
    for (int j : viz)
    {
        double livre = cap * (double)y[i] - atendido_pela_sede(x, demanda, i);
        if (livre <= EPS)
            break;
        int residual = calcule_demanda_residual(x, w, demanda, j);
        if (residual <= 0)
            continue;
        int a = min(residual, (int)floor(livre + EPS));
        if (a > 0)
            x[i][j] += (double)a / demanda[j];
    }
}

double ganho_ponderado(int i, double livre, const vector<int> &viz, const vector<int> &residual,
                       vector<vector<double>> &dist)
{
    const double fatorTempo = 0.28 / 60;
    double ganho = 0;
    for (int j : viz)
    {
        if (livre <= EPS)
            break;
        int a = min(residual[j], (int)floor(livre + EPS));
        if (a <= 0)
            continue;
        ganho += a * (1 - fatorTempo * dist[i][j]);
        livre -= a;
    }
    return ganho;
}

void heuristica_construtiva(vector<vector<double>> &x, vector<int> &y, vector<vector<double>> &w,
                            vector<pair<int, int>> &demanda_ordenada, vector<int> &demanda,
                            vector<vector<double>> &dist, vector<int> &sedes, vector<int> &depositos,
                            vector<int> &preselected, int cap, int p, int R, bool atenderGrandes, bool &viavel)
{
    int n = demanda.size();
    int budget = p;

    vector<int> alpha(n, 0);
    for (int i = 0; i < n; i++)
    {
        if (sedes[i] != 1)
            continue;
        double demanda_possivel = 0;
        for (int j = 0; j < n; j++)
            if (dist[i][j] <= R)
                demanda_possivel += demanda[j];
        alpha[i] = min(p, (int)ceil(demanda_possivel / cap));
    }

    auto abrir_sede = [&](int i) -> bool
    {
        int precisa = max(1, (int)ceil((double)demanda[i] / cap));
        if (sedes[i] != 1 || budget < precisa || precisa > alpha[i])
            return false;
        x[i][i] = 1.0;
        y[i] = precisa;
        budget -= precisa;
        return true;
    };

    for (int i = 0; i < n; i++)
    {
        if (preselected[i] == 1 && sedes[i] == 1)
        {
            if (!abrir_sede(i))
            {
                viavel = false;
                cout << "ERRO: sem mamografos suficientes para abrir a sede pre-selecionada " << i << endl;
            }
        }
    }

    // necessidade_restante (M_res) soma os mamografos reservados para os
    // municipios grandes de O ainda sem sede e ainda nao analisados.
    // reservado[h] indica se h ainda esta incluido nessa soma.
    long long necessidade_restante = 0;
    vector<bool> reservado(n, false);
    auto liberar_reserva = [&](int h)
    {
        if (reservado[h])
        {
            necessidade_restante -= (int)ceil((double)demanda[h] / cap);
            reservado[h] = false;
        }
    };
    if (atenderGrandes)
    {
    for (auto &par : demanda_ordenada)
    {
        if (par.first <= cap)
            break;
        if (sedes[par.second] == 1 && x[par.second][par.second] < 0.5)
        {
            necessidade_restante += (int)ceil((double)par.first / cap);
            reservado[par.second] = true;
        }
    }

    for (auto &par : demanda_ordenada)
    {
        int j = par.second;
        if (par.first <= cap)
            break;

        int precisa = (int)ceil((double)demanda[j] / cap);
        bool candidata = (sedes[j] == 1 && x[j][j] < 0.5);
        int residual = calcule_demanda_residual(x, w, demanda, j);
        if (residual <= 0)
        {
            liberar_reserva(j);
            continue;
        }

        vector<int> servidores;
        for (int i = 0; i < n; i++)
            if (x[i][i] > 0.5 && demanda[i] > cap && dist[i][j] <= R && i != j)
                servidores.push_back(i);
        sort(servidores.begin(), servidores.end(), [&](int a, int b)
             { return dist[a][j] < dist[b][j]; });

        double folga = 0;
        int adicionaveis = 0;
        for (int i : servidores)
        {
            folga += cap * (double)y[i] - atendido_pela_sede(x, demanda, i);
            adicionaveis += alpha[i] - y[i];
        }
        int extras = (int)ceil(max(0.0, residual - folga) / cap);
        int custo_remoto = (extras <= min(adicionaveis, budget)) ? extras : INT_MAX;

        int custo_proprio = INT_MAX;
        if (candidata && precisa <= budget && precisa <= alpha[j])
            custo_proprio = precisa;

        bool abrir_propria = (custo_proprio < INT_MAX) &&
                             (budget >= necessidade_restante || custo_proprio <= custo_remoto);

        liberar_reserva(j);

        if (abrir_propria)
        {
            abrir_sede(j);
            continue;
        }

        for (int i : servidores)
        {
            if (residual <= 0)
                break;
            double livre = cap * (double)y[i] - atendido_pela_sede(x, demanda, i);
            int a = min(residual, (int)floor(livre + EPS));
            if (a > 0)
            {
                x[i][j] += (double)a / demanda[j];
                residual -= a;
            }
        }

        vector<pair<int, int>> maquinas_adicionadas;
        for (int i : servidores)
        {
            int adicionadas = 0;
            while (residual > 0 && budget > 0 && y[i] < alpha[i])
            {
                double atendido = atendido_pela_sede(x, demanda, i);
                int a = min(residual, (int)floor(cap * (double)(y[i] + 1) - atendido + EPS));
                if (a <= 0 || atendido + a < TMIN * cap * (y[i] + 1) - EPS)
                    break;
                y[i]++;
                budget--;
                adicionadas++;
                x[i][j] += (double)a / demanda[j];
                residual -= a;
            }
            if (adicionadas > 0)
                maquinas_adicionadas.push_back({i, adicionadas});
            if (residual <= 0)
                break;
        }

        if (residual > 0 && custo_proprio < INT_MAX)
        {
            for (auto &ma : maquinas_adicionadas)
            {
                y[ma.first] -= ma.second;
                budget += ma.second;
            }
            for (int i : servidores)
                x[i][j] = 0;
            if (budget >= custo_proprio)
            {
                abrir_sede(j);
                continue;
            }
            residual = calcule_demanda_residual(x, w, demanda, j);
        }
        if (residual > 0)
        {
            vector<int> candidatas;
            for (int h = 0; h < n; h++)
                if (x[h][h] < 0.5 && sedes[h] == 1 && demanda[h] > cap && dist[h][j] <= R && h != j)
                    candidatas.push_back(h);
            sort(candidatas.begin(), candidatas.end(), [&](int a, int b)
                 { return dist[a][j] < dist[b][j]; });

            for (int h : candidatas)
            {
                if (residual <= 0)
                    break;
                if (!abrir_sede(h))
                    continue;
                liberar_reserva(h); // h ganhou sede e nao precisa mais de reserva
                double livre = cap * (double)y[h] - atendido_pela_sede(x, demanda, h);
                int a = min(residual, (int)floor(livre + EPS));
                if (a > 0)
                {
                    x[h][j] += (double)a / demanda[j];
                    residual -= a;
                }
                while (residual > 0 && budget > 0 && y[h] < alpha[h])
                {
                    double atendido = atendido_pela_sede(x, demanda, h);
                    a = min(residual, (int)floor(cap * (double)(y[h] + 1) - atendido + EPS));
                    if (a <= 0 || atendido + a < TMIN * cap * (y[h] + 1) - EPS)
                        break;
                    y[h]++;
                    budget--;
                    x[h][j] += (double)a / demanda[j];
                    residual -= a;
                }
            }
        }

        if (residual > 0)
        {
            viavel = false;
            cout << "ERRO: municipio " << j << " (dem=" << demanda[j]
                 << " > cap) nao pode ser totalmente atendido por sedes fixas (restam " << residual << ")" << endl;
        }
    }
    }

    for (auto &par : demanda_ordenada)
    {
        int i = par.second;
        if (x[i][i] > 0.5)
            atender_vizinhos(i, x, w, y, demanda, dist, depositos, cap, R);
    }

    vector<vector<int>> viz(n);
    for (int i = 0; i < n; i++)
        if (sedes[i] == 1)
            viz[i] = vizinhos_elegiveis(i, dist, R, demanda, depositos, cap);

    while (budget > 0)
    {
        vector<int> residual(n);
        for (int j = 0; j < n; j++)
            residual[j] = calcule_demanda_residual(x, w, demanda, j);

        int melhor_i = -1;
        double melhor_ganho = 0, melhor_D = -1;

        for (int i = 0; i < n; i++)
        {
            if (sedes[i] != 1 || y[i] >= alpha[i])
                continue;

            long long D = 0;
            for (int j : viz[i])
                D += residual[j];

            double ganho;
            if (x[i][i] > 0.5)
            {
                double atendido = atendido_pela_sede(x, demanda, i);
                double livre = cap * (double)(y[i] + 1) - atendido;
                double extra = min((double)D, livre);
                if (extra <= EPS || atendido + extra < TMIN * cap * (y[i] + 1) - EPS)
                    continue;
                ganho = ganho_ponderado(i, livre, viz[i], residual, dist);
            }
            else
            {
                if (demanda[i] > cap || residual[i] < demanda[i] - EPS)
                    continue;
                if (min((double)(demanda[i] + D), (double)cap) < TMIN * cap - EPS)
                    continue;
                ganho = demanda[i] + ganho_ponderado(i, cap - (double)demanda[i], viz[i], residual, dist);
            }

            if (ganho > melhor_ganho + EPS || (fabs(ganho - melhor_ganho) <= EPS && D > melhor_D))
            {
                melhor_ganho = ganho;
                melhor_D = D;
                melhor_i = i;
            }
        }

        if (melhor_i == -1)
            break;

        if (x[melhor_i][melhor_i] < 0.5)
        {
            x[melhor_i][melhor_i] = 1.0;
            y[melhor_i] = 1;
        }
        else
            y[melhor_i]++;
        budget--;
        atender_vizinhos(melhor_i, x, w, y, demanda, dist, depositos, cap, R);
    }

    for (int i = 0; i < n; i++)
    {
        if (x[i][i] > 0.5 && atendido_pela_sede(x, demanda, i) < TMIN * cap * y[i] - EPS)
        {
            viavel = false;
            cout << "ERRO: sede " << i << " abaixo da utilizacao minima de " << TMIN * 100 << "%" << endl;
        }
    }
}

// Parametros da capacidade efetiva (Tabela de parametros da tese):
// THETA = vartheta (exames perdidos por preparacao dos equipamentos),
// TAU = tau = (4 exames/h) / (60 km/h).
const double THETA = 4.0;
const double TAU = 1.0 / 15.0;

// Cada MMU k em D e representada separadamente. A rota e guardada com os
// indices dos municipios: rota[0] e rota.back() sao o no k, cujas distancias
// sao as do seu municipio-sede l (d_kj = d_lj); as posicoes internas sao os
// municipios visitados.
struct MMU
{
    int sede;                            // municipio-sede l, com (k,l) em T
    int indice;                          // posicao de k em K_l
    vector<int> rota;                    // [k, ..., k]
    vector<pair<int, int>> atendimentos; // (municipio, exames atendidos)
};

// rho_k(a, ell) = Gamma - vartheta * a - tau * ell
double capacidade_efetiva(int a, double ell, int cap)
{
    return cap - THETA * a - TAU * ell;
}

// Na rota fechada, a = numero de municipios visitados (arcos que chegam a
// municipios de N); o arco de retorno ao no k nao gera preparacao.
double capacidade_efetiva_rota(const vector<int> &rota, const vector<vector<double>> &dist, int cap)
{
    if (rota.size() < 3)
        return cap;
    int a = rota.size() - 2;
    double ell = 0.0;
    for (int i = 0; i + 1 < (int)rota.size(); i++)
        ell += dist[rota[i]][rota[i + 1]];
    return capacidade_efetiva(a, ell, cap);
}

vector<int> construir_rota_mmu(vector<vector<double>> &dist, vector<int> &demanda_residual,
                               vector<int> &demanda, vector<int> &depositos,
                               int sede, int cap, int distMax, bool prio)
{
    int n = dist.size();
    vector<int> rota;
    double ell = 0.0;
    int a;
    int Q;

    if (prio)
    {
        rota = {sede, sede, sede}; // [k, l, k], arcos de distancia nula
        a = 1;
        Q = demanda[sede];
    }
    else
    {
        rota = {sede, sede}; // [k, k]
        a = 0;
        Q = 0;
    }

    vector<int> candidatos;
    for (int i = 0; i < n; i++)
    {
        if (depositos[i] || demanda[i] > cap)
            continue;
        if (demanda_residual[i] <= 0)
            continue;
        if ((double)demanda_residual[i] < DELTA_MIN * demanda[i] - EPS)
            continue;
        candidatos.push_back(i);
    }

    while (!candidatos.empty())
    {
        double melhor_custo = numeric_limits<double>::max();
        int melhor_candidato = -1;
        int melhor_posicao = -1;
        double melhor_ell = 0.0;

        for (int cand : candidatos)
        {
            for (int pos = 1; pos < (int)rota.size(); pos++)
            {
                int u = rota[pos - 1];
                int v = rota[pos];

                // Delta_max nao se aplica aos arcos incidentes ao no k
                if (pos - 1 != 0 && dist[u][cand] > distMax)
                    continue;
                if (pos != (int)rota.size() - 1 && dist[cand][v] > distMax)
                    continue;

                double novo_ell = ell - dist[u][v] + dist[u][cand] + dist[cand][v];
                if (capacidade_efetiva(a + 1, novo_ell, cap) >= Q + demanda_residual[cand] - EPS)
                {
                    double custo = dist[u][cand] + dist[cand][v] - dist[u][v];
                    if (custo < melhor_custo)
                    {
                        melhor_custo = custo;
                        melhor_candidato = cand;
                        melhor_posicao = pos;
                        melhor_ell = novo_ell;
                    }
                }
            }
        }

        if (melhor_candidato == -1)
            break;

        rota.insert(rota.begin() + melhor_posicao, melhor_candidato);
        ell = melhor_ell;
        a++;
        Q += demanda_residual[melhor_candidato];

        candidatos.erase(remove(candidatos.begin(), candidatos.end(), melhor_candidato), candidatos.end());
    }

    return rota;
}

void atender_municipios_MMU_fechado(vector<vector<double>> &x, vector<vector<double>> &w,
                                    vector<MMU> &mmus, vector<int> &demanda,
                                    vector<int> &depositos, vector<int> &r,
                                    vector<vector<double>> &dist, int cap, int distMax, bool &viavel)
{
    int n = demanda.size();

    // w[j][l] acumula o atendimento de j por todas as MMUs de K_l
    for (int l = 0; l < n; l++)
    {
        if (depositos[l] != 1)
            continue;

        for (int m = 0; m < r[l]; m++)
        {
            bool prio = (demanda[l] <= cap) && (x[l][l] < 0.5) && (w[l][l] < EPS);

            if (prio && capacidade_efetiva(1, 0.0, cap) < demanda[l] - EPS)
            {
                viavel = false;
                cout << "ERRO: MMU " << m + 1 << " do municipio-sede " << l
                     << " nao tem capacidade efetiva para atender o proprio municipio-sede" << endl;
                prio = false;
            }

            vector<int> demanda_residual(n, 0);
            for (int j = 0; j < n; j++)
                demanda_residual[j] = calcule_demanda_residual(x, w, demanda, j);

            MMU mmu;
            mmu.sede = l;
            mmu.indice = m;
            mmu.rota = construir_rota_mmu(dist, demanda_residual, demanda, depositos, l, cap, distMax, prio);

            for (int i = 1; i + 1 < (int)mmu.rota.size(); i++)
            {
                int j = mmu.rota[i];
                int atendido = (j == l) ? demanda[l] : demanda_residual[j];
                if (atendido > 0)
                {
                    w[j][l] += (double)atendido / demanda[j];
                    mmu.atendimentos.push_back({j, atendido});
                }
            }
            mmus.push_back(mmu);
        }

        // Municipio-sede de MMUs em H nao atendido por sede fixa nem por MMU de K_l
        if (demanda[l] <= cap && x[l][l] < 0.5 && w[l][l] < 1.0 - 1e-4)
        {
            viavel = false;
            cout << "ERRO: nenhuma MMU do municipio-sede " << l << " pode atende-lo integralmente" << endl;
        }
    }
}

bool verificar_viabilidade(int n, int cap, int p, int R, int distMax,
                           vector<int> &sedes, vector<int> &depositos, vector<int> &r,
                           vector<int> &demanda, vector<int> &preselected,
                           vector<vector<double>> &dist,
                           vector<vector<double>> &x, vector<int> &y, vector<vector<double>> &w,
                           vector<MMU> &mmus, vector<string> &nomes, bool atenderGrandes)
{
    bool ok = true;
    auto falha = [&](const string &msg)
    {
        cout << "VIOLACAO: " << msg << endl;
        ok = false;
    };

    for (int j = 0; j < n; j++)
    {
        double s = 0;
        for (int i = 0; i < n; i++)
            s += x[i][j];
        for (int k = 0; k < n; k++)
            s += w[j][k];
        if (s > 1.0 + EPS)
            falha("municipio " + nomes[j] + " atendido acima da demanda (fracao " + to_string(s) + ")");
    }

    int soma_y = 0;
    for (int i = 0; i < n; i++)
    {
        soma_y += y[i];
        bool aberta = x[i][i] > 0.5;

        if ((aberta || y[i] > 0) && sedes[i] != 1)
            falha("sede aberta em municipio nao candidato " + nomes[i]);
        if (aberta && y[i] < 1)
            falha("sede " + nomes[i] + " aberta sem mamografo");
        if (!aberta && y[i] > 0)
            falha("mamografos alocados em sede fechada " + nomes[i]);

        double atendido = atendido_pela_sede(x, demanda, i);
        if (atendido > cap * (double)y[i] + EPS)
            falha("sede " + nomes[i] + " acima da capacidade");
        if (aberta && atendido < TMIN * cap * y[i] - EPS)
            falha("sede " + nomes[i] + " abaixo da utilizacao minima (Tmin)");

        for (int j = 0; j < n; j++)
        {
            if (x[i][j] > EPS)
            {
                if (!aberta)
                    falha("atendimento fixo a partir de sede fechada " + nomes[i]);
                if (dist[i][j] > R)
                    falha("atendimento fixo fora do raio R: " + nomes[i] + " -> " + nomes[j]);
            }
        }

        if (sedes[i] == 1)
        {
            double demanda_possivel = 0;
            for (int j = 0; j < n; j++)
                if (dist[i][j] <= R)
                    demanda_possivel += demanda[j];
            int alpha = min(p, (int)ceil(demanda_possivel / cap));
            if (y[i] > alpha)
                falha("sede " + nomes[i] + " com y acima de alpha");
            if (preselected[i] == 1 && !aberta)
                falha("sede pre-selecionada " + nomes[i] + " nao aberta");
        }
    }
    if (soma_y > p)
        falha("total de mamografos excede p");

    for (int j = 0; j < n; j++)
    {
        if (demanda[j] <= cap)
            continue;
        double s_grandes = 0;
        for (int i = 0; i < n; i++)
        {
            if (x[i][j] > EPS)
            {
                if (demanda[i] > cap && dist[i][j] <= R)
                    s_grandes += x[i][j];
                else
                    falha("municipio grande " + nomes[j] + " atendido por sede inelegivel " + nomes[i]);
            }
        }
        for (int k = 0; k < n; k++)
            if (w[j][k] > EPS)
                falha("municipio grande " + nomes[j] + " atendido por MMU");
        if (atenderGrandes && fabs(s_grandes - 1.0) > 1e-4)
            falha("municipio grande " + nomes[j] + " sem atendimento fixo integral");
    }

    for (int k = 0; k < n; k++)
    {
        if (depositos[k] != 1 || demanda[k] > cap)
            continue;
        double v_k = (x[k][k] > 0.5) ? 1.0 : 0.0;
        if (fabs(w[k][k] + v_k - 1.0) > 1e-4)
            falha("deposito " + nomes[k] + " sem atendimento integral");
    }

    // Rotas e atendimentos de cada MMU k em D
    vector<vector<double>> w_rotas(n, vector<double>(n, 0));
    vector<int> mmus_por_sede(n, 0);
    for (const MMU &mmu : mmus)
    {
        const vector<int> &rota = mmu.rota;
        string nome_mmu = "MMU " + to_string(mmu.indice + 1) + " de " + nomes[mmu.sede];
        mmus_por_sede[mmu.sede]++;
        if (depositos[mmu.sede] != 1)
            falha(nome_mmu + " sediada fora de um municipio-sede de MMUs");
        if (rota.size() < 2 || rota.front() != mmu.sede || rota.back() != mmu.sede)
            falha(nome_mmu + " com rota que nao comeca e termina no no da MMU");

        // Delta_max entre municipios consecutivos (arcos incidentes ao no k excluidos)
        for (int i = 1; i + 2 < (int)rota.size(); i++)
            if (dist[rota[i]][rota[i + 1]] > distMax + EPS)
                falha("arco acima de distMax na rota da " + nome_mmu);

        double atendido_mmu = 0;
        for (const auto &at : mmu.atendimentos)
        {
            int j = at.first;
            if (find(rota.begin() + 1, rota.end() - 1, j) == rota.end() - 1)
                falha(nome_mmu + " atende municipio fora da rota: " + nomes[j]);
            w_rotas[j][mmu.sede] += (double)at.second / demanda[j];
            atendido_mmu += at.second;
        }
        for (int i = 1; i + 1 < (int)rota.size(); i++)
        {
            int j = rota[i];
            int atendido_j = 0;
            for (const auto &at : mmu.atendimentos)
                if (at.first == j)
                    atendido_j += at.second;
            if (atendido_j < DELTA_MIN * demanda[j] - 1e-4)
                falha("municipio visitado " + nomes[j] + " atendido abaixo de delta_min pela " + nome_mmu);
        }

        double rho = capacidade_efetiva_rota(rota, dist, cap);
        if (atendido_mmu > rho + 1e-4)
            falha(nome_mmu + " atende acima da capacidade efetiva rho");
    }
    for (int l = 0; l < n; l++)
        if (mmus_por_sede[l] > r[l])
            falha("mais MMUs que r_l no municipio-sede " + nomes[l]);
    for (int j = 0; j < n; j++)
        for (int l = 0; l < n; l++)
            if (fabs(w[j][l] - w_rotas[j][l]) > 1e-6)
                falha("atendimento de " + nomes[j] + " pelas MMUs de " + nomes[l] + " sem rota correspondente");

    if (ok)
        cout << "\nSOLUCAO VIAVEL: todas as restricoes foram satisfeitas.\n"
             << endl;
    else
        cout << "\nSOLUCAO INVIAVEL (ver violacoes acima).\n"
             << endl;
    return ok;
}

void imprimir_solucao(int n, vector<int> &demanda, vector<string> &nomes, vector<vector<double>> &x, vector<vector<double>> &w, vector<int> &y, int cap)
{
    for (int i = 0; i < n; i++)
    {
        if (x[i][i] == 1.0)
        {
            cout << nomes[i] << " tem " << y[i] << " mamografos fixos e atende os municipios:\n\n";
            for (int j = 0; j < n; j++)
            {
                if (x[i][j] > 0.0)
                {
                    cout << nomes[j] << " (" << demanda[j] * x[i][j] << "/" << demanda[j] << ") " << endl;
                }
            }
            double taxa = atendido_pela_sede(x, demanda, i) / (cap * (double)y[i]);
            cout << "Taxa de utilizacao " << taxa * 100 << "%" << endl;
            cout << "\n-------------------------------------------------" << endl;
        }
    }

    cout << "\nCobertura possivel " << funcao_objetivo(x, w, demanda) << " exames\n\n"
         << endl;
}

double calcular_distancia_rota(const vector<int> &rota, vector<vector<double>> &dist)
{
    double distancia = 0.0;
    for (int i = 0; i < (int)rota.size() - 1; i++)
    {
        distancia += dist[rota[i]][rota[i + 1]];
    }
    return distancia;
}

int main(int argc, char *argv[])
{
    setlocale(LC_ALL, "Portuguese");

    if (argc < 3)
    {
        cerr << "Uso: " << argv[0] << " <arquivo_dados> <arquivo_municipios> [--R valor] [--distMax valor] [--atenderGrandes 0|1]\n";
        return 1;
    }

    int n, cap, p, R = 0, distMax = 0;
    bool atenderGrandes = true;
    vector<string> arguments(argv + 1, argv + argc);
    ifstream dados(argv[1]);
    ifstream municipios(argv[2]);

    for (size_t i = 2; i < arguments.size(); i += 2)
    {
        auto arg_name = arguments[i];
        auto arg_value = arguments[i + 1];
        if (arg_name == "--R")
        {
            R = stof(arg_value);
        }
        else if (arg_name == "--distMax")
        {
            distMax = stoi(arg_value);
        }
        else if (arg_name == "--atenderGrandes")
        {
            atenderGrandes = (arg_value == "1" || arg_value == "true" || arg_value == "sim");
        }
    }

    vector<string> nomes;
    string linha;

    if (municipios.is_open())
    {
        while (getline(municipios, linha))
        {
            linha.erase(std::remove(linha.begin(), linha.end(), '\r'), linha.end());
            linha.erase(std::remove(linha.begin(), linha.end(), '\n'), linha.end());

            nomes.push_back(linha);
        }
        municipios.close();
    }

    dados >> n >> cap >> p;
    vector<int> sedes(n, 0), depositos(n, 0), r(n, 0), demanda(n, 0), preselected(n, 0);
    vector<vector<double>> dist(n, vector<double>(n, 0));
    vector<MMU> mmus;
    vector<vector<double>> x(n, vector<double>(n, 0)), w(n, vector<double>(n, 0));
    vector<int> y(n, 0);
    vector<pair<int, int>> demanda_ordenada;

    for (int i = 0; i < n; i++)
        dados >> sedes[i];
    for (int i = 0; i < n; i++)
        dados >> depositos[i];
    for (int i = 0; i < n; i++)
        dados >> r[i];
    for (int i = 0; i < n; i++)
        dados >> demanda[i];
    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            dados >> dist[i][j];
        }
    }
    for (int i = 0; i < n; i++)
        dados >> preselected[i];

    for (int i = 0; i < n; i++)
    {
        demanda_ordenada.push_back(make_pair(demanda[i], i));
    }
    sort(demanda_ordenada.begin(), demanda_ordenada.end(), compareFirstColumn);

    bool viavel = true;
    heuristica_construtiva(x, y, w, demanda_ordenada, demanda, dist, sedes, depositos, preselected, cap, p, R, atenderGrandes, viavel);
    atender_municipios_MMU_fechado(x, w, mmus, demanda, depositos, r, dist, cap, distMax, viavel);
    imprimir_solucao(n, demanda, nomes, x, w, y, cap);
    cout << "\nCobertura provavel de " << fixed << funcao_probabilidade(x, w, dist, demanda, sedes, R, n) << " exames\n\n";

    const string SEP_SEDE(60, '=');
    const string SEP_MMU(60, '-');

    vector<int> sedes_mmu;
    vector<vector<const MMU *>> mmusPorSede(n);
    for (const MMU &mmu : mmus)
    {
        if (mmusPorSede[mmu.sede].empty())
            sedes_mmu.push_back(mmu.sede);
        mmusPorSede[mmu.sede].push_back(&mmu);
    }
    for (int l : sedes_mmu)
        sort(mmusPorSede[l].begin(), mmusPorSede[l].end(),
             [](const MMU *a, const MMU *b) { return a->indice < b->indice; });

    double distancia_total = 0.0;
    cout << fixed << setprecision(6);
    for (int l : sedes_mmu)
    {
        for (const MMU *pm : mmusPorSede[l])
        {
            double dist_rota = calcular_distancia_rota(pm->rota, dist);
            distancia_total += dist_rota;
            cout << "Distância da rota realizada pela MMU " << pm->indice + 1
                 << " da sede de MMUs " << nomes[l] << ": " << dist_rota << endl;
        }
    }
    cout << "Distância total: " << distancia_total << endl;
    cout << "\n\n";
    cout << setprecision(2);

    cout << SEP_SEDE << endl;
    cout << "ROTAS DAS MMUs (exames realizados pela MMU / demanda do municipio)" << endl;
    cout << SEP_SEDE << endl;

    for (int l : sedes_mmu)
    {
        for (size_t idx = 0; idx < mmusPorSede[l].size(); idx++)
        {
            const MMU &mmu = *mmusPorSede[l][idx];

            if (idx > 0)
                cout << SEP_MMU << endl;

            if ((int)mmu.rota.size() <= 2)
            {
                cout << "A MMU " << mmu.indice + 1 << " do municipio " << nomes[l] << ": rota vazia" << endl;
                continue;
            }

            cout << "A MMU " << mmu.indice + 1 << " do municipio " << nomes[l] << " faz a seguinte rota:" << endl;
            cout << "  " << nomes[l] << " (base)" << endl;
            double examesMMU = 0;
            for (int i = 1; i < (int)mmu.rota.size() - 1; i++)
            {
                int jj = mmu.rota[i];
                int atendida = 0;
                for (const auto &at : mmu.atendimentos)
                    if (at.first == jj)
                        atendida = at.second;
                examesMMU += atendida;
                cout << "  " << nomes[jj] << " (" << atendida << "/" << demanda[jj] << ")" << endl;
            }
                cout << "  " << nomes[l] << " (base)" << endl;

            double cap_efetiva = capacidade_efetiva_rota(mmu.rota, dist, cap);
            cout << "Distância: " << calcular_distancia_rota(mmu.rota, dist) << " km  |  Utilizacao: "
                 << (examesMMU / cap_efetiva) * 100 << "% (capacidade efetiva: " << cap_efetiva << ")" << endl;
        }
        cout << SEP_SEDE << endl;
    }
    cout << setprecision(6);

    bool viavel_modelo = verificar_viabilidade(n, cap, p, R, distMax, sedes, depositos, r, demanda,
                                               preselected, dist, x, y, w, mmus, nomes, atenderGrandes);
    if (!viavel)
        cout << "AVISO: a construcao reportou inviabilidades (mensagens ERRO acima)." << endl;

    return (viavel && viavel_modelo) ? 0 : 2;
}
