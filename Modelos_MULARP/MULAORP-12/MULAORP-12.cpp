#include <ilcplex/ilocplex.h>
#include <algorithm>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <string>
#include <ctime>
#include <vector>
#include <cmath>

typedef struct timespec timespec_t;
ILOSTLBEGIN
#define BILLION 1000000000L

IloEnv env;
int i, j;
int n;
int cap;
int p;
int R;
int distMax;
int m = 0;

vector<int> N;
vector<int> D;
vector<int> P;
vector<pair<int, int>> pares;
vector<string> nomes;
string linha;

double TiLim = 3600;

const double EPS = 1e-6;

long arredondaInteiro(double v)
{
    return lround(v);
}

int main(int argc, char **argv)
{

    try
    {

        vector<string> arguments(argv + 1, argv + argc);
        ifstream entrada(argv[1]);
        ifstream cidades(argv[2]);

        for (int i = 2; i < (int)arguments.size(); i += 2)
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
        }
        entrada >> n;
        entrada >> cap;
        entrada >> p;

        IloNumArray sedes(env, n);
        for (j = 0; j < n; j++)
        {
            entrada >> sedes[j];
        }

        vector<float> Tmin(n, 0.5);
        vector<float> delta_min(n, 0.1);
        vector<vector<float>> delta(n, vector<float>(n, 0));
        IloNumArray depot(env, n);
        for (j = 0; j < n; j++)
        {
            entrada >> depot[j];
        }

        IloNumArray r(env, n);
        for (j = 0; j < n; j++)
        {
            entrada >> r[j];
        }

        IloNumArray dem(env, n);
        for (j = 0; j < n; j++)
        {
            entrada >> dem[j];
        }

        IloArray<IloNumArray> d(env, n);
        for (i = 0; i < n; i++)
        {
            d[i] = IloNumArray(env, n);
        }

        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                entrada >> d[i][j];
            }
        }

        IloNumArray preselected(env, n);
        for (i = 0; i < n; i++)
        {
            entrada >> preselected[i];
        }

        const double fatorTempo = 0.28 / 60;
        for (i = 0; i < n; i++)
        {
            if (sedes[i] != 1)
                continue;

            for (j = 0; j < n; j++)
            {
                if (d[i][j] <= R)
                {
                    delta[i][j] = (1 - fatorTempo * d[i][j]) * dem[j];
                }
            }
        }

        if (entrada.is_open() && entrada.good())
        {
            string line = "";
            line = (line).c_str();
            while (getline(entrada, line))
            {
            }
        }
        else
        {
            cout << "Falha ao abrir arquivo";
        }

        for (i = 0; i < n; i++)
        {
            N.push_back(i);
        }

        for (i = 0; i < n; i++)
        {
            if (depot[i] == 1)
            {
                P.push_back(i);
                for (int rep = 0; rep < (int)(r[i] + 0.5); rep++)
                {
                    D.push_back(n + m);
                    pares.push_back(make_pair(n + m, i));
                    m++;
                }
            }
        }

        IloModel model(env);

        vector<vector<IloNumVar>> x(n, vector<IloNumVar>(n));
        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                bool create = true;
                if (d[i][j] > R)
                    create = false;
                if (i == j && sedes[i] == 0)
                    create = false;
                if (create)
                    x[i][j] = IloNumVar(env, 0, 1);
            }
        }

        vector<IloIntVar> y(n);
        for (i = 0; i < n; i++)
        {
            if (sedes[i] != 0)
            {
                y[i] = IloIntVar(env, 0, p);
            }
        }

        IloNumVarArray w(env, n, 0, 1);

        vector<IloBoolVar> v(n);
        for (i = 0; i < n; i++)
        {
            if (sedes[i] != 0)
            {
                v[i] = IloBoolVar(env);
            }
        }

        IloBoolVarArray b(env, n);

        vector<vector<IloBoolVar>> z(n + m, vector<IloBoolVar>(n + m));
        for (i = 0; i < n + m; i++)
        {
            for (j = 0; j < n + m; j++)
            {
                bool create = true;
                if (i == j)
                    create = false;
                if (j >= n)
                    create = false;
                if (i < n && j < n && d[i][j] > distMax)
                    create = false;
                if (create)
                    z[i][j] = IloBoolVar(env);
            }
        }

        vector<vector<IloNumVar>> u(n + m, vector<IloNumVar>(n + m));
        for (i = 0; i < n + m; i++)
        {
            for (j = 0; j < n + m; j++)
            {
                if (i != j && j < n)
                {
                    u[i][j] = IloNumVar(env, 0, cap);
                }
            }
        }

        vector<vector<IloIntVar>> X(n, vector<IloIntVar>(n));
        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                if (x[i][j].getImpl())
                    X[i][j] = IloIntVar(env, 0, cap * p);
            }
        }
        IloIntVarArray W(env, n, 0, cap);

        vector<int> alpha(n, 0);
        for (int i = 0; i < n; i++)
        {
            float demanda_possivel = 0.0;
            for (int j = 0; j < n; j++)
            {
                if (d[i][j] <= R)
                    demanda_possivel += dem[j];
            }
            alpha[i] = min(p, (int)ceil(demanda_possivel / cap));
        }

        IloExpr fo1(env);
        IloExpr fo2(env);

        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                if (x[i][j].getImpl())
                    fo1 += delta[i][j] * x[i][j];
            }
        }

        for (j = 0; j < n; j++)
        {
            fo2 += dem[j] * w[j];
        }

        model.add(IloMaximize(env, fo1 + fo2));
        fo1.end();
        fo2.end();

        for (j = 0; j < n; j++)
        {
            IloExpr Expr5(env);
            for (i = 0; i < n; i++)
            {
                if (x[i][j].getImpl())
                    Expr5 += x[i][j];
            }
            Expr5 += w[j];
            model.add(Expr5 <= 1);
            Expr5.end();
        }

        for (i = 0; i < n; i++)
        {
            IloExpr Expr3(env);
            for (j = 0; j < n; j++)
            {
                if (x[i][j].getImpl())
                    Expr3 += dem[j] * x[i][j];
            }
            if (y[i].getImpl())
            {
                model.add(Expr3 <= cap * y[i]);
            }
            else
            {
                model.add(Expr3 <= 0);
            }
            Expr3.end();
        }


        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                if (x[i][j].getImpl())
                {
                    if (v[i].getImpl())
                    {
                        model.add(x[i][j] <= v[i]);
                    }
                    else
                    {
                        model.add(x[i][j] <= 0);
                    }
                }
            }
        }

        for (i = 0; i < n; i++)
        {
            if (y[i].getImpl())
            {
                if (v[i].getImpl())
                {
                    model.add(y[i] <= alpha[i] * v[i]);
                }
                else
                {
                    model.add(y[i] <= 0);
                }
            }
        }

        for (i = 0; i < n; i++)
        {
            if (x[i][i].getImpl() && v[i].getImpl())
            {
                model.add(x[i][i] == v[i]);
            }
            else if (x[i][i].getImpl())
            {
                model.add(x[i][i] == 0);
            }
            else if (v[i].getImpl())
            {
                model.add(v[i] == 0);
            }
        }

        IloExpr Expr2(env);
        for (j = 0; j < n; j++)
        {
            if (y[j].getImpl())
                Expr2 += y[j];
        }
        model.add(Expr2 == p);
        Expr2.end();

        for (j = 0; j < n; j++)
        {
            IloExpr Expr6(env);
            for (i = 0; i < n + m; i++)
            {
                if (z[i][j].getImpl())
                    Expr6 += z[i][j];
            }
            model.add(Expr6 == b[j]);
            Expr6.end();
        }

        for (auto k : pares)
        {
            IloExpr Expr14(env);
            for (j = 0; j < n; j++)
            {
                if (z[k.first][j].getImpl())
                    Expr14 += z[k.first][j];
            }
            model.add(Expr14 <= 1);
            Expr14.end();
        }

        IloExpr Expr7(env);

        for (j = 0; j < n; j++)
        {
            Expr7 += dem[j] * w[j];
        }
        model.add(Expr7 <= m * cap);
        Expr7.end();

        for (j = 0; j < n; j++)
        {
            IloExpr Expr12(env);
            IloExpr Expr13(env);

            for (i = 0; i < n + m; i++)
            {
                if (z[i][j].getImpl())
                    Expr12 += z[i][j];
            }

            for (i = 0; i < n; i++)
            {
                if (z[j][i].getImpl())
                    Expr13 += z[j][i];
            }
            model.add(Expr12 - Expr13 >= 0);
            Expr12.end();
            Expr13.end();
        }

        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                if (z[i][j].getImpl() || z[j][i].getImpl())
                {
                    IloExpr expr(env);
                    if (z[i][j].getImpl())
                        expr += z[i][j];
                    if (z[j][i].getImpl())
                        expr += z[j][i];
                    model.add(expr <= 1);
                    expr.end();
                }
            }
        }

        for (j = 0; j < n; j++)
        {
            IloExpr Expr9(env);
            IloExpr Expr10(env);

            for (i = 0; i < n + m; i++)
            {
                if (u[i][j].getImpl())
                    Expr9 += u[i][j];
            }

            for (i = 0; i < n + m; i++)
            {
                if (u[j][i].getImpl())
                    Expr10 += u[j][i];
            }
            model.add(Expr9 - Expr10 >= dem[j] * w[j]);
            Expr9.end();
            Expr10.end();
        }

        vector<vector<IloNumVar>> e(n, vector<IloNumVar>(n));
        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                e[i][j] = IloNumVar(env, 0, 1);
            }
        }

        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                model.add(e[i][j] <= w[i]);
            }
        }

        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                if (z[i][j].getImpl())
                {
                    model.add(e[i][j] >= w[i] - (1 - z[i][j]));
                }
                else
                {
                    model.add(e[i][j] >= w[i] - 1);
                }
            }
        }

        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                if (z[i][j].getImpl())
                {
                    model.add(e[i][j] <= z[i][j]);
                }
                else
                {
                    model.add(e[i][j] <= 0);
                }
            }
        }

        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                if (u[i][j].getImpl())
                {
                    if (z[i][j].getImpl())
                    {
                        model.add(u[i][j] <= cap * z[i][j] - dem[i] * e[i][j]);
                    }
                    else
                    {
                        model.add(u[i][j] <= -dem[i] * e[i][j]);
                    }
                }
            }
        }

        for (int k = n; k < n + m; k++)
        {
            for (j = 0; j < n; j++)
            {
                if (z[k][j].getImpl() && u[k][j].getImpl())
                {
                    model.add(cap * z[k][j] >= u[k][j]);
                }
                else if (u[k][j].getImpl())
                {
                    model.add(0 >= u[k][j]);
                }
            }
        }

        for (j = 0; j < n; j++)
        {
            if (dem[j] > cap)
            {
                IloExpr Expr11(env);
                for (i = 0; i < n; i++)
                {
                    if ((d[i][j] <= R) && (dem[i] > cap))
                    {
                        if (x[i][j].getImpl())
                            Expr11 += x[i][j];
                    }
                }
                model.add(Expr11 == 1);
                Expr11.end();
            }
        }

        for (auto l : P)
        {
            if (dem[l] <= cap)
            {
                IloExpr expr(env);
                IloExpr exprZ(env);
                for (auto k : pares)
                {
                    if (k.second == l && z[k.first][l].getImpl())
                    {
                        expr += z[k.first][l];
                        exprZ += z[k.first][l];
                    }
                }
                if (x[l][l].getImpl())
                    expr += x[l][l];
                model.add(expr == 1);
                model.add(exprZ <= w[l]);
                expr.end();
                exprZ.end();
            }
        }

        for (i = 0; i < n; i++)
        {
            if (sedes[i] == 1)
            {
                IloExpr Expr15(env);
                for (j = 0; j < n; j++)
                {
                    if (d[i][j] <= R)
                    {
                        if (x[i][j].getImpl())
                            Expr15 += dem[j] * x[i][j];
                    }
                }
                if (y[i].getImpl())
                {
                    model.add(Expr15 >= Tmin[i] * cap * y[i]);
                }
                else
                {
                    model.add(Expr15 >= 0);
                }
                Expr15.end();
            }
        }

        for (j = 0; j < n; j++)
        {
            model.add(w[j] <= b[j]);
        }

        for (j = 0; j < n; j++)
        {
            model.add(w[j] >= delta_min[j] * b[j]);
        }

        for (i = 0; i < n; i++)
        {
            if (preselected[i] == 1)
            {
                if (x[i][i].getImpl())
                {
                    model.add(x[i][i] == 1);
                }
            }
        }

        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                if (X[i][j].getImpl())
                {
                    model.add(X[i][j] == dem[j] * x[i][j]);
                }
            }
        }

        for (j = 0; j < n; j++)
        {
            model.add(W[j] == dem[j] * w[j]);
        }

        IloCplex cplex(model);
        cplex.extract(model);
        cplex.setParam(IloCplex::Param::TimeLimit, TiLim);
        cplex.setParam(IloCplex::Param::Threads, 1);

        timespec_t startTime;
        clock_gettime(CLOCK_MONOTONIC, &startTime);
        double tempo;

        if (!cplex.solve())
        {
            env.error() << "Nao se pode resolver" << endl;
            throw(-1);
        }

        float demanda_total = 0;
        float demanda_total_atendida = 0;

        for (i = 0; i < n; i++)
        {
            demanda_total += dem[i];
        }
        cout << "\nDemanda total do estado:  " << fixed << setprecision(0) << demanda_total << endl;

        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                if (x[i][j].getImpl())
                    demanda_total_atendida += dem[j] * cplex.getValue(x[i][j]);
            }
        }

        demanda_total = 0;
        for (i = 0; i < n; i++)
        {
            demanda_total += dem[i] * cplex.getValue(w[i]);
        }

        cout << "Demanda atendida = " << fixed << setprecision(0) << demanda_total_atendida + demanda_total << endl;

        cout << "Demanda atendida pelos mamografos fixos = " << fixed << setprecision(0) << demanda_total_atendida << endl;
        cout << "Demanda atendida pelas MMUs = " << fixed << setprecision(0) << demanda_total << endl;

        if (cidades.is_open())
        {
            while (getline(cidades, linha))
            {
                linha.erase(std::remove(linha.begin(), linha.end(), '\r'), linha.end());
                linha.erase(std::remove(linha.begin(), linha.end(), '\n'), linha.end());

                nomes.push_back(linha);
            }
            cidades.close();
        }
        cout << endl;

        float distancia_total = 0;

        for (i = 0; i < n; i++)
        {
            float demanda_atendida = 0;
            float distancia_fixos = 0;
            float qntd_cidades_atendidas = 0;

            if (x[i][i].getImpl() && cplex.getValue(x[i][i]) > 0.9)
            {
                double mamografos_alocados = y[i].getImpl() ? cplex.getValue(y[i]) : 0;
                cout << "-------------------------------------------------------------" << endl;
                cout << nomes[i] << " tem " << lround(mamografos_alocados) << " mamografos alocados e atende aos seguintes municipios: " << endl;
                for (j = 0; j < n; j++)
                {
                    if (x[i][j].getImpl() && cplex.getValue(x[i][j]) > EPS)
                    {
                        cout << nomes[j] << " (" << arredondaInteiro(dem[j] * cplex.getValue(x[i][j])) << "/" << arredondaInteiro(dem[j]) << ")" << endl;
                        demanda_atendida += dem[j] * cplex.getValue(x[i][j]);
                        distancia_fixos += d[i][j];
                        if (i != j)
                        {
                            qntd_cidades_atendidas += 1;
                        }
                    }
                }

                if (mamografos_alocados > EPS)
                {
                    cout << "Taxa de utilizacao: " << (float(demanda_atendida) / (cap * mamografos_alocados)) * 100 << "%" << endl;
                }
                cout << "Distancia total ate a sede: " << distancia_fixos << endl;
                if (qntd_cidades_atendidas > 0)
                {
                    cout << "Distancia media: " << float(distancia_fixos) / qntd_cidades_atendidas << endl;
                }
                else
                {
                    cout << "Distancia media: " << 0 << endl;
                }
            }
        }
        cout << "\n\n"
             << endl;

        const string SEP_SEDE(60, '=');
        const string SEP_MMU(60, '-');

        auto arcoUsado = [&](int a, int b2) -> bool
        {
            return z[a][b2].getImpl() && cplex.getValue(z[a][b2]) > 0.5;
        };

        auto sequenciaRota = [&](int k) -> vector<int>
        {
            vector<int> seq;
            vector<bool> visitado(n, false);
            int atual = k;
            while (true)
            {
                int prox = -1;
                for (int jj = 0; jj < n; jj++)
                {
                    if (!visitado[jj] && arcoUsado(atual, jj))
                    {
                        prox = jj;
                        break;
                    }
                }
                if (prox < 0)
                    break;
                visitado[prox] = true;
                seq.push_back(prox);
                atual = prox;
            }
            return seq;
        };

        auto distanciaRota = [&](int k, int l) -> double
        {
            vector<int> seq = sequenciaRota(k);
            double dist = 0;
            int anterior = l;
            for (int jj : seq)
            {
                dist += d[anterior][jj];
                anterior = jj;
            }
            return dist;
        };

        vector<vector<int>> mmusPorSede;
        for (auto l : P)
        {
            vector<int> lista;
            for (auto k : pares)
                if (k.second == l)
                    lista.push_back(k.first);
            mmusPorSede.push_back(lista);
        }

        cout << setprecision(2);

        cout << setprecision(6);
        for (size_t s = 0; s < P.size(); s++)
        {
            int l = P[s];
            for (size_t idx = 0; idx < mmusPorSede[s].size(); idx++)
            {
                double dist = distanciaRota(mmusPorSede[s][idx], l);
                distancia_total += dist;
                cout << "Distância da rota realizada pela MMU " << idx + 1
                     << " da sede de MMUs " << nomes[l] << ": " << dist << endl;
            }
        }
        cout << "Distância total: " << distancia_total << endl;
        cout << "\n\n";
        cout << setprecision(2);

        cout << SEP_SEDE << endl;
        cout << "ROTAS DAS MMUs (exames realizados pela MMU / demanda do municipio)" << endl;
        cout << SEP_SEDE << endl;

        for (size_t s = 0; s < P.size(); s++)
        {
            int l = P[s];
            for (size_t idx = 0; idx < mmusPorSede[s].size(); idx++)
            {
                int k = mmusPorSede[s][idx];

                if (idx > 0)
                    cout << SEP_MMU << endl;

                vector<int> seq = sequenciaRota(k);

                if (seq.empty())
                {
                    cout << "A MMU " << idx + 1 << " do municipio " << nomes[l] << ": rota vazia" << endl;
                    continue;
                }

                cout << "A MMU " << idx + 1 << " do municipio " << nomes[l] << " faz a seguinte rota:" << endl;
                cout << "  " << nomes[l] << " (base)" << endl;
                double examesMMU = 0;
                for (int jj : seq)
                {
                    double w_j = w[jj].getImpl() ? cplex.getValue(w[jj]) : 0;
                    long atendida = arredondaInteiro(dem[jj] * w_j);
                    examesMMU += atendida;
                    cout << "  " << nomes[jj] << " (" << atendida << "/" << arredondaInteiro(dem[jj]) << ")" << endl;
                }

                cout << "Distância: " << distanciaRota(k, l) << " km  |  Utilizacao: "
                     << (examesMMU / cap) * 100 << "%" << endl;
            }
            cout << SEP_SEDE << endl;
        }
    }

    catch (IloException &ex)
    {
        cerr << "ERRO: " << ex << endl;
    }
    catch (...)
    {
        cerr << "ERRO!" << endl;
    }

    env.end();
    return 0;
}
