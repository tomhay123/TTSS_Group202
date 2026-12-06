#include "dot_product.hpp"
#include <cstddef>
#include <omp.h>
#include <stdexcept>
#include <vector>

namespace {
struct alignas(64) PaddedDouble {
    double value = 0.0;
};
}

double dot_omp_manual_padded(const std::vector<double>& a,
                             const std::vector<double>& b,
                             int num_threads) {
    if (a.size() != b.size()) {
        throw std::invalid_argument("dot_omp_manual_padded: vector size mismatch");
    }
    if (num_threads <= 0) {
        num_threads = 1;
    }

    const std::size_t n = a.size();
    std::vector<PaddedDouble> partial(static_cast<std::size_t>(num_threads));

    #pragma omp parallel num_threads(num_threads)
    {
        const int tid = omp_get_thread_num();
        double local_sum = 0.0;

        #pragma omp for schedule(static)
        for (std::size_t i = 0; i < n; ++i) {
            local_sum += a[i] * b[i];
        }
        partial[static_cast<std::size_t>(tid)].value = local_sum;
    }

    double total = 0.0;
    for (int t = 0; t < num_threads; ++t) {
        total += partial[static_cast<std::size_t>(t)].value;
    }
    return total;
}
