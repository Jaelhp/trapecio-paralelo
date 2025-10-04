public class Trapecio {
    static double f(double x) {
        return 2.0 * x * x + 3.0 * x + 0.5;
    }

    public static void main(String[] args) {
        double a = 2.0, b = 20.0;
        int Nmax = 100000;     // límite de seguridad
        double eps = 1e-12;    // criterio de convergencia

        double prev = Double.NaN;

        for (int n = 1; n <= Nmax; n++) {
            double val = integrate(a, b, n);

            // Imprime solo cada 50 iteraciones (para no llenar la consola)
            if (n % 50 == 0) {
                System.out.println("n=" + n + " -> " + val);
            }

            if (!Double.isNaN(prev) && Math.abs(val - prev) < eps) {
                System.out.println("Valor repetido (eps=" + eps + ") en n=" + n);
                break;
            }
            prev = val;
        }
    }

    static double integrate(double a, double b, int n) {
        if (n <= 0) return 0.0;
        double h = (b - a) / n;
        double sum = 0.5 * (f(a) + f(b));
        for (int i = 1; i < n; i++) {
            sum += f(a + i * h);
        }
        return sum * h;
    }
}
