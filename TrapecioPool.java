import java.util.concurrent.*;
import java.util.*;

class ThreadPool {
    private final ExecutorService executor;

    public ThreadPool(int nThreads) {
        executor = Executors.newFixedThreadPool(nThreads);
    }

    public <T> Future<T> submit(Callable<T> task) {
        return executor.submit(task);
    }

    public void shutdown() {
        executor.shutdown();
    }
}

public class TrapecioPool {
    static double f(double x) {
        return 2.0 * x * x + 3.0 * x + 0.5;
    }

    static double integratePool(double a, double b, int n, ThreadPool pool, int poolSize) throws Exception {
        if (n <= 0) return 0.0;
        double h = (b - a) / n;
        if (n == 1) return h * ((f(a) + f(b)) / 2.0);

        int internal = n - 1;
        int tasks = Math.min(poolSize, internal);
        List<Future<Double>> futures = new ArrayList<>();

        for (int t = 0; t < tasks; t++) {
            int start = 1 + (t * internal) / tasks;
            int end = 1 + ((t + 1) * internal) / tasks - 1;
            futures.add(pool.submit(() -> {
                double s = 0.0;
                for (int i = start; i <= end; i++) {
                    double x = a + i * h;
                    s += f(x);
                }
                return s;
            }));
        }

        double sumInternal = 0.0;
        for (Future<Double> fut : futures) {
            sumInternal += fut.get();
        }
        return h * ((f(a) + f(b)) / 2.0 + sumInternal);
    }

    public static void main(String[] args) throws Exception {
        double a = 2.0, b = 20.0;
        int Nmax = 100000;             // límite de seguridad
        int threads = Runtime.getRuntime().availableProcessors();
        double eps = 1e-12;            // criterio de parada

        ThreadPool pool = new ThreadPool(threads);

        double prev = Double.NaN;
        for (int n = 1; n <= Nmax; n++) {
            double val = integratePool(a, b, n, pool, threads);

            // Imprimir cada 50 iteraciones
            if (n % 50 == 0) {
                System.out.println("n=" + n + " -> " + val);
            }

            if (!Double.isNaN(prev) && Math.abs(val - prev) < eps) {
                System.out.println("Valor repetido (eps=" + eps + ") en n=" + n);
                break;
            }
            prev = val;
        }

        pool.shutdown();
    }
}

