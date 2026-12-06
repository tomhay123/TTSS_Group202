#include "dot_product.hpp"
#include "../common/timer.hpp"
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    std::size_t n = 10000000ULL;
    int runs = 5;
    if (argc >= 2) {
        n = static_cast<std::size_t>(std::stoull(argv[1]));
    }
    if (argc >= 3) {
        runs = std::stoi(argv[2]);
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

    Timer t_comp;
    for (int r = 1; r <= runs; ++r) {
        t_comp.start();
        double res = dot_seq(a, b);
        t_comp.stop();
        const double compute_ms = t_comp.elapsed_ms();
        std::cout << "run=" << r
                  << " n=" << n
                  << " init_ms=" << std::fixed << std::setprecision(6) << init_ms
                  << " compute_ms=" << std::fixed << std::setprecision(6) << compute_ms
                  << " res=" << std::setprecision(10) << res
                  << '\n';
    }
    return 0;
}