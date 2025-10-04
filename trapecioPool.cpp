// trapecioPool.cpp
#include <iostream>
#include <vector>
#include <thread>
#include <queue>
#include <future>
#include <functional>
#include <mutex>
#include <condition_variable>
#include <cmath>
#include <limits>
#include <cstdlib>
#include <atomic>

// === Clase ThreadPool ===
class ThreadPool {
public:
    ThreadPool(size_t n) : stop(false) {
        for (size_t i = 0; i < n; ++i) {
            workers.emplace_back([this] {
                while (true) {
                    std::function<void()> task;
                    {
                        std::unique_lock<std::mutex> lock(this->queue_mutex);
                        this->condition.wait(lock, [this] { return this->stop || !this->tasks.empty(); });
                        if (this->stop && this->tasks.empty()) return;
                        task = std::move(this->tasks.front());
                        this->tasks.pop();
                    }
                    task();
                }
            });
        }
    }

    template<class F, class... Args>
    auto submit(F&& f, Args&&... args) -> std::future<typename std::invoke_result<F, Args...>::type> {
        using return_type = typename std::invoke_result<F, Args...>::type;

        auto task = std::make_shared<std::packaged_task<return_type()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );

        std::future<return_type> res = task->get_future();
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            if (stop) throw std::runtime_error("submit on stopped ThreadPool");
            tasks.emplace([task]() { (*task)(); });
        }
        condition.notify_one();
        return res;
    }

    ~ThreadPool() {
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            stop = true;
        }
        condition.notify_all();
        for (std::thread &worker : workers) worker.join();
    }

private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;
    std::mutex queue_mutex;
    std::condition_variable condition;
    bool stop;
};

// === Función a integrar ===
double f(double x) {
    return 2.0 * x * x + 3.0 * x + 0.5;
}

// === Integración con ThreadPool ===
double integratePool(double a, double b, int n, ThreadPool &pool, int poolSize) {
    if (n <= 0) return 0.0;
    double h = (b - a) / static_cast<double>(n);
    if (n == 1) return h * ((f(a) + f(b)) / 2.0);

    int internal = n - 1;
    int tasks = std::min(poolSize, internal);

    // memoria dinámica para futuros
    std::future<double>* futures = new std::future<double>[tasks];

    for (int t = 0; t < tasks; ++t) {
        int start = 1 + (t * internal) / tasks;
        int end = 1 + ((t + 1) * internal) / tasks - 1;
        futures[t] = pool.submit([=]() {
            double s = 0.0;
            for (int i = start; i <= end; i++) {
                double x = a + i * h;
                s += f(x);
            }
            return s;
        });
    }

    double sumInternal = 0.0;
    for (int t = 0; t < tasks; ++t) {
        sumInternal += futures[t].get();
    }

    delete[] futures; // liberar memoria
    return h * ((f(a) + f(b)) / 2.0 + sumInternal);
}

// === Programa principal ===
int main(int argc, char** argv) {
    double a = 2.0, b = 20.0;
    int Nmax = 100000;
    int threads = std::thread::hardware_concurrency();
    double eps = 1e-12;

    if (argc >= 2) a = atof(argv[1]);
    if (argc >= 3) b = atof(argv[2]);
    if (argc >= 4) Nmax = atoi(argv[3]);
    if (argc >= 5) threads = atoi(argv[4]);
    if (argc >= 6) eps = atof(argv[5]);

    ThreadPool pool(threads);

    double prev = std::numeric_limits<double>::quiet_NaN();
    for (int n = 1; n <= Nmax; n++) {
        double val = integratePool(a, b, n, pool, threads);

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

