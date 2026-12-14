#include "histogram.hpp"
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <omp.h>
#include <stdexcept>

namespace {
bool use_custom_runtime_schedule() {
    const char* env = std::getenv("OMP_SCHEDULE");
    return (env != nullptr && *env != '\0' && std::strcmp(env, "static") != 0);
}
}

std::vector<uint64_t> hist_omp_reduction(const std::vector<uint32_t>& data,
                                         uint32_t num_bins,
                                         int num_threads) {
    if (num_bins == 0) {
        throw std::invalid_argument("hist_omp_reduction: num_bins must be > 0");
    }
    if (num_threads <= 0) {
        num_threads = 1;
    }

    std::vector<uint64_t> hist(num_bins, 0);
    uint64_t* raw = hist.data();
    const std::size_t n = data.size();

    if (!use_custom_runtime_schedule()) {
        #pragma omp parallel for num_threads(num_threads) schedule(static) reduction(+:raw[:num_bins])
        for (std::size_t i = 0; i < n; ++i) {
            ++raw[data[i]];
        }
    } else {
        #pragma omp parallel for num_threads(num_threads) schedule(runtime) reduction(+:raw[:num_bins])
        for (std::size_t i = 0; i < n; ++i) {
            ++raw[data[i]];
        }
    }
    return hist;
}
