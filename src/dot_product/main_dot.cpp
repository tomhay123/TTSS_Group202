#include "dot_product.hpp"
#include "../common/timer.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

static std::string get_schedule_label() {
    const char* env = std::getenv("OMP_SCHEDULE");
    return (env && *env) ? std::string(env) : std::string("static");
}

static double run_dot_once(const std::string& method,
                           const std::vector<double>& a,
                           const std::vector<double>& b,
                           int threads) {
    if (method == "seq") return dot_seq(a, b);
    if (method == "manual_padded") return dot_omp_manual_padded(a, b, threads);
#ifdef HAS_DOT_REDUCTION
    if (method == "omp_reduction") return dot_omp_reduction(a, b, threads);
#endif
    return 0.0;
}

static void measure_method(const std::string& method,
                           const std::vector<double>& a,
                           const std::vector<double>& b,
                           int threads,
                           int runs,
                           double init_ms,
                           double ref_res,
                           const std::string& sched) {
    volatile double warmup = run_dot_once(method, a, b, threads);
    (void)warmup;

    Timer t_comp;
    for (int r = 1; r <= runs; ++r) {
        t_comp.start();
        double res = run_dot_once(method, a, b, threads);
        t_comp.stop();

        double compute_ms = t_comp.elapsed_ms();
        double cost_ms = compute_ms * threads;
        double abs_err = std::fabs(res - ref_res);
        double rel_err = abs_err / std::max(1.0, std::fabs(ref_res));

        std::cout << method << ',' << a.size() << ',' << threads << ','
                  << sched << ',' << r << ','
                  << std::fixed << std::setprecision(4)
                  << init_ms << ',' << compute_ms << ',' << cost_ms << ','
                  << std::setprecision(12) << res << ','
                  << std::scientific << std::setprecision(3)
                  << abs_err << ',' << rel_err << std::defaultfloat << '\n';
    }
}

int main(int argc, char* argv[]) {
    std::size_t n = 10000000ULL;
    int runs = 5;
    int threads = 4;

    if (argc >= 2) n = static_cast<std::size_t>(std::stoull(argv[1]));
    if (argc >= 3) runs = std::stoi(argv[2]);
    if (argc >= 4) threads = std::stoi(argv[3]);

    Timer t_init;
    t_init.start();

    std::vector<double> a(n), b(n);
    std::mt19937_64 rng(202);
    std::uniform_real_distribution<double> dist(-1.0, 1.0);
    for (std::size_t i = 0; i < n; ++i) {
        a[i] = dist(rng);
        b[i] = dist(rng);
    }

    t_init.stop();
    double init_ms = t_init.elapsed_ms();
    double ref_res = dot_seq(a, b);
    std::string sched = get_schedule_label();

    if (threads == 1) {
        measure_method("seq", a, b, 1, runs, init_ms, ref_res, "serial");
    }
    measure_method("manual_padded", a, b, threads, runs, init_ms, ref_res, sched);
#ifdef HAS_DOT_REDUCTION
    measure_method("omp_reduction", a, b, threads, runs, init_ms, ref_res, sched);
#endif

    return 0;
}
