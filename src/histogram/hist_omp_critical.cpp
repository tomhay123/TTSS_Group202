#include "histogram.hpp"
#include <cstddef>
#include <omp.h>
#include <stdexcept>

std::vector<uint64_t> hist_omp_critical(const std::vector<uint32_t>& data,
                                        uint32_t num_bins,
                                        int num_threads) {
    if (num_bins == 0) {
        throw std::invalid_argument("hist_omp_critical: num_bins must be > 0");
    }
    if (num_threads <= 0) {
        num_threads = 1;
    }

    std::vector<uint64_t> hist(num_bins, 0);
    const std::size_t n = data.size();

    #pragma omp parallel for num_threads(num_threads) schedule(static)
    for (std::size_t i = 0; i < n; ++i) {
        const uint32_t b = data[i];
        #pragma omp critical(hist_update)
        {
            ++hist[b];
        }
    }
    return hist;
}