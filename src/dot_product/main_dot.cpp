#include "dot_product.hpp"
#include "../common/timer.hpp"

#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace {
template <typename Func>
void benchmark_method(const std::string& name,
                      std::size_t n,
                      int threads,
                      int runs,
                      double init_ms,
                      double ref_res,
                      Func fn) {

    Timer t_comp;
    for (int r = 1; r <= runs; ++r) {
        t_comp.start();
        double res = fn();
        t_comp.stop();
        const double compute_ms = t_comp.elapsed_ms();
        const double abs_err = std::fabs(res - ref_res);

        std::cout << "method=" << name
                  << " threads=" << threads
                  << " run=" << r
                  << " n=" << n
                  << " init_ms=" << std::fixed << std::setprecision(4) << init_ms
                  << " compute_ms=" << std::fixed << std::setprecision(4) << compute_ms
                  << " res=" << std::setprecision(10) << res
                  << " abs_err=" << std::scientific << std::setprecision(2) << abs_err
                  << std::defaultfloat << '\n';
    }
}
} 

int main(int argc, char* argv[]) {
    std::size_t n = 10000000ULL;
    int runs = 5;
    int threads = 4;

    if (argc >= 2) {
        n = static_cast<std::size_t>(std::stoull(argv[1]));
    }
    if (argc >= 3) {
        runs = std::stoi(argv[2]);
    }
    if (argc >= 4) {
        threads = std::stoi(argv[3]);
    }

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
    const double init_ms = t_init.elapsed_ms();

    const double ref_res = dot_seq(a, b);

    benchmark_method("seq", n, 1, runs, init_ms, ref_res,
                     [&]() { return dot_seq(a, b); });
    benchmark_method("manual_unpadded", n, threads, runs, init_ms, ref_res,
                     [&]() { return dot_omp_manual_unpadded(a, b, threads); });
    benchmark_method("manual_padded", n, threads, runs, init_ms, ref_res,
                     [&]() { return dot_omp_manual_padded(a, b, threads); });

    return 0;
}
