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
int mD = 0;
float L;
int maxPorBase = 1000000; // sem limite: ate L MMUs novas no mesmo municipio-base (--maxPorBase muda)

vector<int> N;
vector<int> D;
vector<int> P;
vector<pair<int, int>> pares;
vector<int> Dhat;
vector<pair<int, int>> simetria;
vector<string> nomes;
string linha;

double TiLim = 10800;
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
            else if (arg_name == "--L")
            {
                L = stoi(arg_value);
            }
            else if (arg_name == "--maxPorBase")
            {
                maxPorBase = stoi(arg_value);
            }
        }

        cout << "\n=====================================================\n";
        cout << "Executando modelo com L = " << L << " (sem depot, so MMUs, ate " << min((int)(L + 0.5), maxPorBase) << " MMU(s) por base)" << endl;
        cout << "=====================================================\n\n";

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
        // Cenario "sem dados de depot": le o TXT normalmente, mas zera o depot
        // para que o conjunto D (MMUs ja existentes) comece vazio.
        for (j = 0; j < n; j++)
        {
            depot[j] = 0;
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
        mD = m;

        // Como D esta vazio, todo municipio passa a ser base candidata (P) para
        // as novas MMUs: o modelo decide onde localiza-las.
        P.clear();
        for (i = 0; i < n; i++)
        {
            P.push_back(i);
        }

        vector<int> primeiraMMU(n, -1); // primeira MMU nova candidata de cada base
        for (auto l : P)
        {
            primeiraMMU[l] = n + m;
            for (int rep = 0; rep < min((int)(L + 0.5), maxPorBase); rep++) // copias candidatas por base
            {
                if (rep > 0)
                    simetria.push_back(make_pair(n + m - 1, n + m));
                Dhat.push_back(n + m);
                pares.push_back(make_pair(n + m, l));
                m++;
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
                y[i] = IloIntVar(env, 0, p);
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
                v[i] = IloBoolVar(env);
        }

        vector<vector<vector<IloBoolVar>>> z(n + m, vector<vector<IloBoolVar>>(n + m, vector<IloBoolVar>(n + m)));
        for (i = 0; i < n + m; i++)
        {
            for (j = 0; j < n + m; j++)
            {
                for (int k = 0; k < n + m; k++)
                {
                    bool create = true;
                    if (k < n)
                        create = false;
                    if ((i >= n && i != k) || (j >= n && j != k) || (i >= n && j >= n))
                        create = false;
                    if (i < n && j < n && d[i][j] > distMax)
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

        IloArray<IloIntVarArray> X(env, n);
        for (i = 0; i < n; i++)
        {
            X[i] = IloIntVarArray(env, n, 0, cap * p);
        }

        vector<vector<IloIntVar>> W(n, vector<IloIntVar>(n + m));
        for (i = 0; i < n; i++)
        {
            for (int k = n; k < n + m; k++)
            {
                W[i][k] = IloIntVar(env, 0, cap);
            }
        }

        vector<IloIntVar> c(n);
        for (i = 0; i < n; i++)
        {
            if (sedes[i] != 0)
                c[i] = IloIntVar(env, 0, 0); // proibido adquirir novos mamografos fixos: so MMUs
        }

        vector<IloBoolVar> q(n + m);
        for (auto k : Dhat)
            q[k] = IloBoolVar(env);

        vector<IloNumVar> rho(n + m);
        for (auto k : pares)
        {
            rho[k.first] = IloNumVar(env, 0, cap);
        }

        vector<int> alpha(n, 0);
        vector<int> alpha_na(n, 0);
        for (int i = 0; i < n; i++)
        {
            float demanda_possivel = 0.0;
            for (int j = 0; j < n; j++)
            {
                if (d[i][j] <= R)
                    demanda_possivel += dem[j];
            }
            alpha[i] = min(p, (int)ceil(demanda_possivel / cap));
            alpha_na[i] = min(p + (int)(L + 0.5), (int)ceil(demanda_possivel / cap));
        }

        IloExpr fo(env);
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
                fo2 += dem[j] * w[j][k];
            }
        }

        fo = fo1 + fo2;

        model.add(IloMaximize(env, fo));
        fo1.end();
        fo2.end();
        fo.end();

        IloExpr Expr5(env);
        IloExpr Expr101(env);

        for (j = 0; j < n; j++)
        {
            for (i = 0; i < n; i++)
            {
                if (x[i][j].getImpl())
                    Expr5 += x[i][j];
            }
            for (int k = n; k < n + m; k++)
            {
                Expr101 += w[j][k];
            }
            model.add(Expr101 + Expr5 <= 1);
            Expr5.end();
            Expr101.end();
            Expr5 = IloExpr(env);
            Expr101 = IloExpr(env);
        }

        IloExpr Expr3(env);

        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                if (x[i][j].getImpl())
                    Expr3 += dem[j] * x[i][j];
            }
            IloExpr rhsYC(env);
            if (y[i].getImpl())
                rhsYC += y[i];
            if (c[i].getImpl())
                rhsYC += c[i];
            model.add(Expr3 <= cap * rhsYC);
            rhsYC.end();
            Expr3.end();
            Expr3 = IloExpr(env);
        }

        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                if (x[i][j].getImpl())
                {
                    if (v[i].getImpl())
                        model.add(x[i][j] <= v[i]);
                    else
                        model.add(x[i][j] <= 0);
                }
            }
        }

        for (i = 0; i < n; i++)
        {
            if (v[i].getImpl())
            {
                IloExpr lhsCap(env);
                if (y[i].getImpl())
                    lhsCap += y[i];
                if (c[i].getImpl())
                    lhsCap += c[i];
                model.add(lhsCap <= alpha_na[i] * v[i]);
                lhsCap.end();
            }
        }

        for (i = 0; i < n; i++)
        {
            if (v[i].getImpl())
            {
                if (x[i][i].getImpl())
                    model.add(x[i][i] == v[i]);
                else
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
        Expr2 = IloExpr(env);

        IloExpr Expr6(env);
        for (int k = n; k < n + m; k++)
        {
            for (j = 0; j < n; j++)
            {
                for (i = 0; i < n; i++)
                {

                    if (z[i][j][k].getImpl())
                        Expr6 += z[i][j][k];
                }
                if (z[k][j][k].getImpl())
                    Expr6 += z[k][j][k];
                model.add(Expr6 == b[j][k]);
                Expr6.end();
                Expr6 = IloExpr(env);
            }
        }

        IloExpr Expr14(env);

        for (auto k : pares)
        {
            for (j = 0; j < n; j++)
            {
                if (z[k.first][j][k.first].getImpl())
                    Expr14 += z[k.first][j][k.first];
            }

            IloExpr rhsCapacity(env);
            if (q[k.first].getImpl())
                rhsCapacity += q[k.first];
            else
                rhsCapacity += 1;
            model.add(Expr14 <= rhsCapacity);
            rhsCapacity.end();
            Expr14.end();
            Expr14 = IloExpr(env);
        }

        IloExpr Expr7(env);
        IloExpr Expr1000(env);
        IloExpr Expr1001(env);

        for (auto k : pares)
        {
            for (j = 0; j < n; j++)
            {
                Expr7 += dem[j] * w[j][k.first];
            }

            for (j = 0; j < n; j++)
            {
                if (z[k.first][j][k.first].getImpl())
                {
                    Expr1000 += z[k.first][j][k.first];
                    Expr1001 += d[k.second][j] * z[k.first][j][k.first];
                }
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
                if (z[j][k.first][k.first].getImpl())
                {
                    Expr1001 += d[j][k.second] * z[j][k.first][k.first];
                }
            }

            IloExpr rhoRhs(env);
            if (q[k.first].getImpl())
                rhoRhs += q[k.first] * cap;
            else
                rhoRhs += cap;
            rhoRhs -= 4 * Expr1000;
            rhoRhs -= 0.066666667 * Expr1001;
            model.add(rho[k.first] == rhoRhs);
            rhoRhs.end();

            model.add(Expr7 <= rho[k.first]);
            Expr7.end();
            Expr1000.end();
            Expr1001.end();
            Expr7 = IloExpr(env);
            Expr1000 = IloExpr(env);
            Expr1001 = IloExpr(env);
        }

        IloExpr Expr123456(env);
        IloExpr Expr1234567(env);

        for (i = 0; i < n; i++)
        {
            if (c[i].getImpl())
                Expr123456 += c[i];
        }

        for (auto k : Dhat)
        {
            Expr1234567 += q[k];
        }

        model.add(Expr123456 + Expr1234567 <= L);
        Expr123456.end();
        Expr1234567.end();
        Expr123456 = IloExpr(env);
        Expr1234567 = IloExpr(env);

        for (auto s : simetria)
        {
            model.add(q[s.first] >= q[s.second]);
        }

        IloExpr Expr12(env);
        IloExpr Expr13(env);
        for (int k = n; k < n + m; k++)
        {
            for (j = 0; j < n; j++)
            {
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
                if (z[j][k][k].getImpl())
                    Expr13 += z[j][k][k];
                model.add(Expr12 == Expr13);
                Expr12.end();
                Expr13.end();
                Expr12 = IloExpr(env);
                Expr13 = IloExpr(env);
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
                        IloExpr exprZZ(env);
                        if (z[i][j][k].getImpl())
                            exprZZ += z[i][j][k];
                        if (z[j][i][k].getImpl())
                            exprZZ += z[j][i][k];
                        model.add(exprZZ <= 1);
                        exprZZ.end();
                    }
                }
            }
        }

        IloExpr Expr9(env);
        IloExpr Expr10(env);
        for (int k = n; k < n + m; k++)
        {
            for (j = 0; j < n; j++)
            {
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
                Expr9 = IloExpr(env);
                Expr10 = IloExpr(env);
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
                    IloExpr rhsE(env);
                    rhsE += w[i][k];
                    rhsE -= 1;
                    if (z[i][j][k].getImpl())
                        rhsE += z[i][j][k];
                    model.add(e[i][j][k] >= rhsE);
                    rhsE.end();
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
                        model.add(e[i][j][k] <= z[i][j][k]);
                    else
                        model.add(e[i][j][k] <= 0);
                }
            }
        }

        for (int k = n; k < n + m; k++)
        {
            for (i = 0; i < n; i++)
            {
                for (j = 0; j < n; j++)
                {
                    IloExpr rhsUZE(env);
                    if (z[i][j][k].getImpl())
                        rhsUZE += cap * z[i][j][k];
                    rhsUZE -= dem[i] * e[i][j][k];
                    model.add(u[i][j][k] <= rhsUZE);
                    rhsUZE.end();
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

        IloExpr Expr11(env);

        for (j = 0; j < n; j++)
        {
            if (dem[j] > cap)
            {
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
                Expr11 = IloExpr(env);
            }
        }

        for (auto l : P)
        {
            if (dem[l] <= cap)
            {
                IloExpr exprWV(env);
                for (auto j_par : pares)
                {
                    if (j_par.second == l && w[l][j_par.first].getImpl())
                        exprWV += w[l][j_par.first];
                }
                if (v[l].getImpl())
                    exprWV += v[l];
                // A base so precisa ser atendida (por suas MMUs ou por fixo)
                // se ela for aberta, i.e., se ao menos uma MMU nova estiver nela.
                if (primeiraMMU[l] >= 0 && q[primeiraMMU[l]].getImpl())
                    model.add(exprWV >= q[primeiraMMU[l]]);
                else
                    model.add(exprWV == 1);
                exprWV.end();
            }
        }

        IloExpr Expr15(env);
        for (i = 0; i < n; i++)
        {
            if (sedes[i] == 1)
            {
                for (j = 0; j < n; j++)
                {
                    if (d[i][j] <= R)
                    {
                        if (x[i][j].getImpl())
                            Expr15 += dem[j] * x[i][j];
                    }
                }

                if (y[i].getImpl())
                    model.add(Expr15 >= Tmin[i] * cap * (y[i] + c[i]));
                else
                    model.add(Expr15 >= 0);
                Expr15.end();
                Expr15 = IloExpr(env);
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
                    model.add(x[i][i] == 1);
            }
        }

        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                if (x[i][j].getImpl())
                    model.add(X[i][j] == dem[j] * x[i][j]);
                else
                    model.add(X[i][j] == 0);
            }
        }

        for (int k = n; k < n + m; k++)
        {
            for (j = 0; j < n; j++)
            {
                model.add(W[j][k] == dem[j] * w[j][k]);
            }
        }

        IloCplex cplex(model);
        cplex.extract(model);
        cplex.setParam(IloCplex::Param::TimeLimit, TiLim);

        timespec_t startTime;
        clock_gettime(CLOCK_MONOTONIC, &startTime);
        double tempo;

        if (!cplex.solve())
        {
            env.error() << "Nao se pode resolver" << endl;
            throw(-1);
        }

        int demanda_total = 0;

        for (i = 0; i < n; i++)
        {
            demanda_total += dem[i];
        }

        cout << "Demanda total do estado:  " << fixed << demanda_total << endl;
        long mmus_novas = 0;
        for (auto k : Dhat)
            mmus_novas += lround(cplex.getValue(q[k]));
        cout << "Capacidade de atendimento = " << (p + mD + mmus_novas) * cap << endl;

        double FO;
        FO = cplex.getObjValue();
        cout << "Demanda provavelmente atendida = " << fixed << FO << endl;

        int demanda_max_possivel = 0;

        for (i = 0; i < n; i++)
        {
            for (j = 0; j < n; j++)
            {
                if (cplex.getValue(X[i][j]) > EPS)
                {
                    demanda_max_possivel += cplex.getValue(X[i][j]);
                }
            }
        }

        for (int k = n; k < n + m; k++)
        {
            for (j = 0; j < n; j++)
            {
                if (cplex.getValue(W[j][k]) > EPS)
                {
                    demanda_max_possivel += cplex.getValue(W[j][k]);
                }
            }
        }

        cout << "Demanda maxima possivel de atender = " << demanda_max_possivel << endl;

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

        for (i = 0; i < n; i++)
        {
            if (c[i].getImpl() && cplex.getValue(c[i]) > EPS)
            {
                cout << lround(cplex.getValue(c[i])) << " mamografo(s) adquirido(s) e localizado(s) no municipio " << nomes[i] << " como mamografo(s) fixo(s)" << endl;
            }

            double novas_mmus = 0;
            for (auto k : pares)
            {
                if (k.second == i && q[k.first].getImpl())
                    novas_mmus += cplex.getValue(q[k.first]);
            }
            if (novas_mmus > 0.5)
            {
                cout << lround(novas_mmus) << " mamografo(s) adquirido(s) e localizado(s) no municipio " << nomes[i] << " como MMU(s)" << endl;
            }
        }

        float distancia_total = 0;

        for (i = 0; i < n; i++)
        {
            float demanda_atendida = 0;
            float distancia_fixos = 0;
            float qntd_cidades_atendidas = 0;

            if (x[i][i].getImpl() && cplex.getValue(x[i][i]) > 0.9)
            {
                double mamografos_alocados = (y[i].getImpl() ? cplex.getValue(y[i]) : 0) + (c[i].getImpl() ? cplex.getValue(c[i]) : 0);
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

                cout << "Taxa de utilizacao: " << (float(demanda_atendida) / (cap * mamografos_alocados)) * 100 << "%" << endl;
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

        auto mmuEmOperacao = [&](int k) -> bool
        {
            return k < n + mD || (q[k].getImpl() && cplex.getValue(q[k]) > 0.5);
        };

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
                if (z[jj][k][k].getImpl())
                    dist += d[jj][l] * cplex.getValue(z[jj][k][k]);
                for (int ii = 0; ii < n; ii++)
                {
                    if (z[ii][jj][k].getImpl())
                        dist += d[ii][jj] * cplex.getValue(z[ii][jj][k]);
                }
            }
            return dist;
        };

        auto sequenciaRota = [&](int k, bool &voltou) -> vector<int>
        {
            vector<int> seq;
            vector<bool> visitado(n, false);
            voltou = false;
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
            if (!seq.empty() && arcoUsado(seq.back(), k, k))
                voltou = true;
            return seq;
        };

        vector<vector<int>> mmusPorSede;
        for (auto l : P)
        {
            vector<int> lista;
            for (auto k : pares)
                if (k.second == l && mmuEmOperacao(k.first))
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

                bool voltou = false;
                vector<int> seq = sequenciaRota(k, voltou);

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
                if (voltou)
                    cout << "  " << nomes[l] << " (base)" << endl;
                else
                    cout << "  ATENCAO: sem arco de retorno para a base" << endl;

                int arcosRota = 0;
                for (int jj = 0; jj < n; jj++)
                {
                    if (arcoUsado(k, jj, k))
                        arcosRota++;
                    if (arcoUsado(jj, k, k))
                        arcosRota++;
                    for (int ii = 0; ii < n; ii++)
                        if (arcoUsado(ii, jj, k))
                            arcosRota++;
                }
                if (arcosRota != (int)seq.size() + (voltou ? 1 : 0))
                    cout << "  ATENCAO: a MMU usa " << arcosRota << " arcos, mas a rota acima tem "
                         << seq.size() + (voltou ? 1 : 0) << " (verificar subrotas)" << endl;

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
