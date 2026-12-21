#include "dot_product.hpp"
#include <cstddef>
#include <omp.h>
#include <stdexcept>

double dot_omp_reduction(const std::vector<double>& a,
                         const std::vector<double>& b,
                         int num_threads) {
    if (a.size() != b.size()) {
        throw std::invalid_argument("dot_omp_reduction: vector size mismatch");
    }
    if (num_threads <= 0) {
        num_threads = 1;
    }

    const std::size_t n = a.size();
    double sum = 0.0;

    #pragma omp parallel for num_threads(num_threads) schedule(static) reduction(+:sum)
    for (std::size_t i = 0; i < n; ++i) {
        sum += a[i] * b[i];
    }

    return sum;
}