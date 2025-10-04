// trapecio.cpp
#include <iostream>
#include <thread>
#include <cmath>
#include <limits>
#include <functional>
#include <vector>

double f(double x) {
    return 2.0 * x * x + 3.0 * x + 0.5;
}

class Integrator {
public:
    std::function<double(double)> func;

    Integrator(std::function<double(double)> f) : func(f) {}

    double integrateParallel(double a, double b, int n, int numThreads) {
        if (n <= 0) return 0.0;
        double h = (b - a) / n;
        if (n == 1) return h * ((func(a) + func(b)) / 2.0);

        int internal = n - 1;
        int m = std::min(numThreads, internal);

        // resultados parciales
        std::vector<double> partial(m, 0.0);
        std::vector<std::thread> threads;
        threads.reserve(m);

        for (int t = 0; t < m; ++t) {
            int start = 1 + (t * internal) / m;
            int end = 1 + ((t + 1) * internal) / m - 1;

            threads.emplace_back([=, &partial]() {
                double s = 0.0;
                for (int i = start; i <= end; i++) {
                    double x = a + i * h;
                    s += f(x);
                }
                partial[t] = s;
            });
        }

        for (auto &th : threads) th.join();

        double sumInternal = 0.0;
        for (int i = 0; i < m; i++) sumInternal += partial[i];

        return h * ((func(a) + func(b)) / 2.0 + sumInternal);
    }
};

int main(int argc, char** argv) {
    double a = 2.0, b = 20.0;
    int Nmax = 100000;
    int numThreads = std::thread::hardware_concurrency();
    if (numThreads == 0) numThreads = 2; // fallback
    double eps = 1e-12;

    if (argc >= 2) a = atof(argv[1]);
    if (argc >= 3) b = atof(argv[2]);
    if (argc >= 4) Nmax = atoi(argv[3]);
    if (argc >= 5) numThreads = atoi(argv[4]);
    if (argc >= 6) eps = atof(argv[5]);

    Integrator integrator(f);

    double prev = std::numeric_limits<double>::quiet_NaN();
    for (int n = 1; n <= Nmax; n++) {
        double val = integrator.integrateParallel(a, b, n, numThreads);

        if (n % 50 == 0)
            std::cout << "n=" << n << " -> " << val << std::endl;

        if (!std::isnan(prev) && std::abs(val - prev) < eps) {
            std::cout << "Valor repetido (eps=" << eps << ") en n=" << n << std::endl;
            break;
        }
        prev = val;
    }
    return 0;
}
