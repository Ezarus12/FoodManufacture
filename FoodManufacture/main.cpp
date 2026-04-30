#include <ilcplex/ilocplex.h>
#include <iostream>
#include <vector>

ILOSTLBEGIN

int main() {
    IloEnv env;
    try {
        IloModel model(env);

        const int num_months = 6;
        const int num_oils = 5;

        const double prices[6][5] = {
            {110, 120, 130, 110, 115},
            {130, 130, 110,  90, 115},
            {110, 140, 130, 100,  95},
            {120, 110, 120, 120, 125},
            {100, 120, 150, 110, 105},
            { 90, 100, 140,  80, 135}
        };

        const double S = 150.0;
        const double C_store = 5.0;
        const double Cap_veg = 200.0;
        const double Cap_oil = 250.0;
        const double Cap_store = 1000.0;
        const double Init = 500.0;
        const double H[5] = { 8.8, 6.1, 2.0, 4.2, 5.0 };

        //Decision variables
        std::vector<std::vector<IloNumVar>> buy(num_months, std::vector<IloNumVar>(num_oils));
        std::vector<std::vector<IloNumVar>> use(num_months, std::vector<IloNumVar>(num_oils));
        std::vector<std::vector<IloNumVar>> store(num_months, std::vector<IloNumVar>(num_oils));
        std::vector<IloNumVar> x(num_months);

        for (int t = 0; t < num_months; ++t) {
            x[t] = IloNumVar(env, 0.0, IloInfinity, ILOFLOAT);
            for (int i = 0; i < num_oils; ++i) {
                buy[t][i] = IloNumVar(env, 0.0, IloInfinity, ILOFLOAT);
                use[t][i] = IloNumVar(env, 0.0, IloInfinity, ILOFLOAT);
                store[t][i] = IloNumVar(env, 0.0, Cap_store, ILOFLOAT);
            }
        }

        //Constraints
        for (int t = 0; t < num_months; ++t) {

            //Balance
            for (int i = 0; i < num_oils; ++i) {
                if (t == 0) {
                    model.add(Init + buy[t][i] - use[t][i] == store[t][i]);
                }
                else {
                    model.add(store[t - 1][i] + buy[t][i] - use[t][i] == store[t][i]);
                }
            }

            //Efficiency
            model.add(use[t][0] + use[t][1] <= Cap_veg);
            model.add(use[t][2] + use[t][3] + use[t][4] <= Cap_oil);

            //final balance
            IloExpr total_use(env);
            for (int i = 0; i < num_oils; ++i) {
                total_use += use[t][i];
            }
            model.add(x[t] == total_use);
            total_use.end();

            //Hardness
            IloExpr hardness(env);
            for (int i = 0; i < num_oils; ++i) {
                hardness += H[i] * use[t][i];
            }
            model.add(hardness >= 3.0 * x[t]);
            model.add(hardness <= 6.0 * x[t]);
            hardness.end();
        }

        for (int i = 0; i < num_oils; ++i) {
            model.add(store[5][i] == Init);
        }

        //Maximalize profit
        IloExpr profit(env);
        for (int t = 0; t < num_months; ++t) {
            profit += S * x[t];
            for (int i = 0; i < num_oils; ++i) {
                profit -= prices[t][i] * buy[t][i];
                profit -= C_store * store[t][i];
            }
        }
        model.add(IloMaximize(env, profit));
        profit.end();

        //Solver
        IloCplex cplex(model);



        if (cplex.solve()) {
            std::cout << "Status rozwiazania: " << cplex.getStatus() << std::endl;
            std::cout << "Optymalny zysk: £" << cplex.getObjValue() << std::endl;
        }
        else {
            std::cout << "Nie znaleziono rozwiazania optymalnego." << std::endl;
        }

    }
    catch (IloException& e) {
        std::cerr << "Zlapano wyjatek Concert Technology: " << e << std::endl;
    }
    catch (...) {
        std::cerr << "Zlapano nieznany wyjatek." << std::endl;
    }

    env.end();
    return 0;
}