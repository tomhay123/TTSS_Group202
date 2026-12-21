#include "../src/common/stats.hpp"
#include "../src/dot_product/dot_product.hpp"
#include <cstddef>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

static int check_case(const std::vector<double>& a,
                      const std::vector<double>& b,
                      const char* label) {
    double ref = dot_seq(a, b);
    int thread_list[] = {1, 2, 4, 8};

    for (int t : thread_list) {
        double r_pad = dot_omp_manual_padded(a, b, t);
        if (!verify_dot_result(r_pad, ref, 1e-9)) {
            std::cerr << "[FAIL] " << label << " manual_padded T=" << t
                      << " got=" << r_pad << " ref=" << ref << '\n';
            return 1;
        }

        double r_red = dot_omp_reduction(a, b, t);
        if (!verify_dot_result(r_red, ref, 1e-9)) {
            std::cerr << "[FAIL] " << label << " omp_reduction T=" << t
                      << " got=" << r_red << " ref=" << ref << '\n';
            return 1;
        }
    }
    std::cout << "[PASS] " << label << " (N=" << a.size() << ", ref=" << ref << ")\n";
    return 0;
}

int main() {
    int failures = 0;

    failures += check_case({}, {}, "empty_N0");

    failures += check_case({3.5}, {-2.0}, "single_N1");

    failures += check_case({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0},
                           {7.0, 6.0, 5.0, 4.0, 3.0, 2.0, 1.0},
                           "odd_N7");

    const std::size_t n = 200000;
    std::vector<double> a(n), b(n);
    std::mt19937_64 rng(202);
    std::uniform_real_distribution<double> dist(-1.0, 1.0);
    for (std::size_t i = 0; i < n; ++i) {
        a[i] = dist(rng);
        b[i] = dist(rng);
    }
    failures += check_case(a, b, "random_N200000");

    bool caught = false;
    try {
        (void)dot_omp_reduction({1.0, 2.0}, {1.0}, 2);
    } catch (const std::invalid_argument&) {
        caught = true;
    }
    if (!caught) {
        std::cerr << "[FAIL] size mismatch did not throw\n";
        ++failures;
    } else {
        std::cout << "[PASS] size_mismatch_exception\n";
    }

    if (failures == 0) {
        std::cout << "ALL DOT PRODUCT TESTS PASSED!\n";
        return 0;
    }
    return 1;
}
