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
int R;
int distMax;
int p;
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

int main(int argc, char *argv[])
{

    try
    {

        vector<string> arguments(argv + 1, argv + argc);
        ifstream entrada(argv[1]);
        ifstream municipios(argv[2]);

        for (int i = 2; i < (int)arguments.size(); i += 2)
        {
            auto arg_nome = arguments[i];
            auto arg_value = arguments[i + 1];

            if (arg_nome == "--R")
            {
                R = stof(arg_value);
            }
            else if (arg_nome == "--distMax")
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

        vector<vector<IloNumVar>> w(n, vector<IloNumVar>(n + m));
        for (i = 0; i < n; i++)
        {
            for (int k = 0; k < n + m; k++)
            {
                if (k >= n)
                    w[i][k] = IloNumVar(env, 0, 1);
            }
        }

        vector<vector<IloBoolVar>> b(n, vector<IloBoolVar>(n + m));
        for (i = 0; i < n; i++)
        {
            for (int k = 0; k < n + m; k++)
            {
                if (k >= n)
                    b[i][k] = IloBoolVar(env);
            }
        }

        vector<IloBoolVar> v(n);
        for (i = 0; i < n; i++)
        {
            if (sedes[i] != 0)
            {
                v[i] = IloBoolVar(env);
            }
        }

        vector<vector<vector<IloBoolVar>>> z(n + m, vector<vector<IloBoolVar>>(n + m, vector<IloBoolVar>(n + m)));
        for (i = 0; i < n + m; i++)
        {
            for (j = 0; j < n + m; j++)
            {
                for (int k = 0; k < n + m; k++)
                {
                    bool create = true;
                    if (i < n && j < n && d[i][j] > distMax)
                        create = false;
                    if (k < n || j >= n)
                        create = false;
                    if (i >= n && i != k)
                        create = false;
                    if (i == j && j == k)
                        create = false;

                    if (create)
                        z[i][j][k] = IloBoolVar(env);
                }
            }
        }

        vector<vector<vector<IloNumVar>>> u(n + m, vector<vector<IloNumVar>>(n + m, vector<IloNumVar>(n + m)));
        for (i = 0; i < n + m; i++)
        {
            for (j = 0; j < n + m; j++)
            {
                for (int k = 0; k < n + m; k++)
                {
                    bool create = true;
                    if (i < n && j < n && d[i][j] > distMax)
                        create = false;
                    if (k < n || j >= n)
                        create = false;
                    if (i >= n && i != k)
                        create = false;
                    if (i == j && j == k)
                        create = false;

                    if (create)
                        u[i][j][k] = IloNumVar(env, 0, cap);
                }
            }
        }

        vector<IloNumVar> rho(n + m);

        for (auto k : pares)
        {
            rho[k.first] = IloNumVar(env, 0, cap);
        }

        vector<vector<vector<IloNumVar>>> e(n + m, vector<vector<IloNumVar>>(n + m, vector<IloNumVar>(n + m)));
        for (i = 0; i < n + m; i++)
        {
            for (j = 0; j < n + m; j++)
            {
                for (int k = 0; k < n + m; k++)
                {
                    if (i < n && j < n && k >= n)
                        e[i][j][k] = IloNumVar(env, 0, 1);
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

        vector<vector<IloIntVar>> W(n, vector<IloIntVar>(n + m));
        for (i = 0; i < n; i++)
        {
            for (int k = 0; k < n + m; k++)
            {
                if (w[i][k].getImpl())
                    W[i][k] = IloIntVar(env, 0, cap);
            }
        }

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

        for (int k = n; k < n + m; k++)
        {
            for (j = 0; j < n; j++)
            {
                if (w[j][k].getImpl())
                    fo2 += dem[j] * w[j][k];
            }
        }

        model.add(IloMaximize(env, fo1 + fo2));
        fo1.end();
        fo2.end();

        for (j = 0; j < n; j++)
        {
            IloExpr Expr5(env);
            IloExpr Expr101(env);
            for (i = 0; i < n; i++)
            {
                if (x[i][j].getImpl())
                    Expr5 += x[i][j];
            }
            for (int k = n; k < n + m; k++)
            {
                if (w[j][k].getImpl())
                    Expr101 += w[j][k];
            }
            model.add(Expr101 + Expr5 <= 1);
            Expr5.end();
            Expr101.end();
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

        for (int k = n; k < n + m; k++)
        {
            for (j = 0; j < n; j++)
            {
                IloExpr Expr6(env);
                for (i = 0; i < n; i++)
                {
                    if (z[i][j][k].getImpl())
                        Expr6 += z[i][j][k];
                }
                if (z[k][j][k].getImpl())
                    Expr6 += z[k][j][k];

                if (b[j][k].getImpl())
                {
                    model.add(Expr6 == b[j][k]);
                }
                else
                {
                    model.add(Expr6 == 0);
                }
                Expr6.end();
            }
        }

        for (auto k : pares)
        {
            IloExpr Expr14(env);
            for (j = 0; j < n; j++)
            {
                if (z[k.first][j][k.first].getImpl())
                    Expr14 += z[k.first][j][k.first];
            }
            model.add(Expr14 <= 1);
            Expr14.end();
        }

        for (auto k : pares)
        {
            IloExpr Expr7(env);
            IloExpr Expr1000(env);
            IloExpr Expr1001(env);

            for (j = 0; j < n; j++)
            {
                if (w[j][k.first].getImpl())
                    Expr7 += dem[j] * w[j][k.first];
            }

            for (i = 0; i < n; i++)
            {
                for (j = 0; j < n; j++)
                {
                    if (z[i][j][k.first].getImpl())
                    {
                        Expr1000 += z[i][j][k.first];
                        Expr1001 += d[i][j] * z[i][j][k.first];
                    }
                }
            }

            for (j = 0; j < n; j++)
            {
                if (z[k.first][j][k.first].getImpl())
                {
                    Expr1000 += z[k.first][j][k.first];
                    Expr1001 += d[k.second][j] * z[k.first][j][k.first];
                }
            }

            model.add(rho[k.first] == cap - 4 * Expr1000 - 0.066666667 * Expr1001);

            model.add(Expr7 <= rho[k.first]);
            Expr7.end();
            Expr1000.end();
            Expr1001.end();
        }

        for (int k = n; k < n + m; k++)
        {
            for (j = 0; j < n; j++)
            {
                IloExpr Expr12(env);
                IloExpr Expr13(env);
                for (i = 0; i < n; i++)
                {
                    if (z[i][j][k].getImpl())
                        Expr12 += z[i][j][k];
                }
                if (z[k][j][k].getImpl())
                    Expr12 += z[k][j][k];

                for (i = 0; i < n; i++)
                {
                    if (z[j][i][k].getImpl())
                        Expr13 += z[j][i][k];
                }
                model.add(Expr12 - Expr13 >= 0);
                Expr12.end();
                Expr13.end();
            }
        }

        for (int k = n; k < n + m; k++)
        {
            for (i = 0; i < n; i++)
            {
                for (j = 0; j < n; j++)
                {
                    if (z[i][j][k].getImpl() || z[j][i][k].getImpl())
                    {
                        IloExpr expr(env);
                        if (z[i][j][k].getImpl())
                            expr += z[i][j][k];
                        if (z[j][i][k].getImpl())
                            expr += z[j][i][k];
                        model.add(expr <= 1);
                        expr.end();
                    }
                }
            }
        }

        for (int k = n; k < n + m; k++)
        {
            for (j = 0; j < n; j++)
            {
                IloExpr Expr9(env);
                IloExpr Expr10(env);
                for (i = 0; i < n; i++)
                {
                    if (u[i][j][k].getImpl())
                        Expr9 += u[i][j][k];
                }
                if (u[k][j][k].getImpl())
                    Expr9 += u[k][j][k];

                for (i = 0; i < n; i++)
                {
                    if (u[j][i][k].getImpl())
                        Expr10 += u[j][i][k];
                }

                model.add(Expr9 - Expr10 >= dem[j] * w[j][k]);
                Expr9.end();
                Expr10.end();
            }
        }

        for (int k = n; k < n + m; k++)
        {
            for (i = 0; i < n; i++)
            {
                for (j = 0; j < n; j++)
                {
                    model.add(e[i][j][k] <= w[i][k]);
                }
            }
        }

        for (int k = n; k < n + m; k++)
        {
            for (i = 0; i < n; i++)
            {
                for (j = 0; j < n; j++)
                {
                    if (z[i][j][k].getImpl())
                    {
                        model.add(e[i][j][k] >= w[i][k] - (1 - z[i][j][k]));
                    }
                    else
                    {
                        model.add(e[i][j][k] >= w[i][k] - 1);
                    }
                }
            }
        }

        for (int k = n; k < n + m; k++)
        {
            for (i = 0; i < n; i++)
            {
                for (j = 0; j < n; j++)
                {
                    if (z[i][j][k].getImpl())
                    {
                        model.add(e[i][j][k] <= z[i][j][k]);
                    }
                    else
                    {
                        model.add(e[i][j][k] <= 0);
                    }
                }
            }
        }

        for (int k = n; k < n + m; k++)
        {
            for (i = 0; i < n; i++)
            {
                for (j = 0; j < n; j++)
                {
                    if (u[i][j][k].getImpl())
                    {
                        if (z[i][j][k].getImpl())
                        {
                            model.add(u[i][j][k] <= cap * z[i][j][k] - dem[i] * e[i][j][k]);
                        }
                        else
                        {
                            model.add(u[i][j][k] <= -dem[i] * e[i][j][k]);
                        }
                    }
                }
            }
        }

        for (int k = n; k < n + m; k++)
        {
            for (j = 0; j < n; j++)
            {
                if (z[k][j][k].getImpl() && u[k][j][k].getImpl())
                {
                    model.add(cap * z[k][j][k] >= u[k][j][k]);
                }
                else if (u[k][j][k].getImpl())
                {
                    model.add(0 >= u[k][j][k]);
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
                for (auto j : pares)
                {
                    if (j.second == l && w[l][j.first].getImpl())
                        expr += w[l][j.first];
                }
                if (v[l].getImpl())
                    expr += v[l];
                model.add(expr == 1);
                expr.end();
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

        for (int k = n; k < n + m; k++)
        {
            for (j = 0; j < n; j++)
            {
                model.add(w[j][k] <= b[j][k]);
            }
        }

        for (int k = n; k < n + m; k++)
        {
            for (j = 0; j < n; j++)
            {
                model.add(w[j][k] >= delta_min[j] * b[j][k]);
            }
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

        for (int k = n; k < n + m; k++)
        {
            for (j = 0; j < n; j++)
            {
                if (W[j][k].getImpl())
                {
                    model.add(W[j][k] == dem[j] * w[j][k]);
                }
            }
        }

        IloCplex cplex(model);
        cplex.extract(model);
        cplex.setParam(IloCplex::Param::Threads, 1);
        cplex.setParam(IloCplex::Param::TimeLimit, TiLim);

        timespec_t startTime;
        clock_gettime(CLOCK_MONOTONIC, &startTime);
        double tempo;

        if (!cplex.solve())
        {
            env.error() << "nao se pode resolver" << endl;
            throw(-1);
        }

        int demanda_total = 0;

        for (i = 0; i < n; i++)
        {
            demanda_total += dem[i];
        }

        cout << "Demanda total do estado:  " << fixed << demanda_total << endl;
        cout << "Capacidade de atendimento = " << (p + m) * cap << endl;

        double FO;
        FO = cplex.getObjValue();
        cout << "Demanda provavelmente atendida = " << fixed << FO << endl;

        int demanda_max_possivel = 0;

        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                if (X[i][j].getImpl() && cplex.getValue(X[i][j]) > EPS)
                {
                    demanda_max_possivel += cplex.getValue(X[i][j]);
                }
            }
        }

        for (int k = n; k < n + m; k++)
        {
            for (j = 0; j < n; j++)
            {
                if (W[j][k].getImpl() && cplex.getValue(W[j][k]) > EPS)
                {
                    demanda_max_possivel += cplex.getValue(W[j][k]);
                }
            }
        }

        cout << "Demanda maxima possivel de atender = " << demanda_max_possivel << endl;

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

        auto arcoUsado = [&](int a, int b2, int k) -> bool
        {
            return z[a][b2][k].getImpl() && cplex.getValue(z[a][b2][k]) > 0.5;
        };

        auto distanciaRota = [&](int k, int l) -> double
        {
            double dist = 0;
            for (int jj = 0; jj < n; jj++)
            {
                if (z[k][jj][k].getImpl())
                    dist += d[l][jj] * cplex.getValue(z[k][jj][k]);
                for (int ii = 0; ii < n; ii++)
                {
                    if (z[ii][jj][k].getImpl())
                        dist += d[ii][jj] * cplex.getValue(z[ii][jj][k]);
                }
            }
            return dist;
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
                    if (!visitado[jj] && arcoUsado(atual, jj, k))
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
                    double w_j = w[jj][k].getImpl() ? cplex.getValue(w[jj][k]) : 0;
                    long atendida = arredondaInteiro(dem[jj] * w_j);
                    examesMMU += atendida;
                    cout << "  " << nomes[jj] << " (" << atendida << "/" << arredondaInteiro(dem[jj]) << ")" << endl;
                }

                int arcosRota = 0;
                for (int jj = 0; jj < n; jj++)
                {
                    if (arcoUsado(k, jj, k))
                        arcosRota++;
                    for (int ii = 0; ii < n; ii++)
                        if (arcoUsado(ii, jj, k))
                            arcosRota++;
                }
                if (arcosRota != (int)seq.size())
                    cout << "  ATENCAO: a MMU usa " << arcosRota << " arcos, mas a rota acima tem "
                         << seq.size() << " (verificar subrotas)" << endl;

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
