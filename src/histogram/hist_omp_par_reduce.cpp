#include "histogram.hpp"
#include <cstddef>
#include <omp.h>
#include <stdexcept>
#include <vector>

namespace {
struct alignas(64) CacheLineBlock {
    uint64_t words[8] = {0, 0, 0, 0, 0, 0, 0, 0};
};
}

std::vector<uint64_t> hist_omp_par_reduce(const std::vector<uint32_t>& data,
                                          uint32_t num_bins,
                                          int num_threads) {
    if (num_bins == 0) {
        throw std::invalid_argument("hist_omp_par_reduce: num_bins must be > 0");
    }
    if (num_threads <= 0) {
        num_threads = 1;
    }

    const std::size_t n = data.size();
    const std::size_t bins = static_cast<std::size_t>(num_bins);
    const std::size_t threads = static_cast<std::size_t>(num_threads);

    const std::size_t blocks_per_thread = (bins + 7ULL) / 8ULL + 1ULL;
    std::vector<CacheLineBlock> storage(threads * blocks_per_thread);
    std::vector<uint64_t> hist(bins, 0);

    #pragma omp parallel num_threads(num_threads)
    {
        const std::size_t tid = static_cast<std::size_t>(omp_get_thread_num());
        uint64_t* my_hist = storage[tid * blocks_per_thread].words;

        #pragma omp for schedule(static)
        for (std::size_t i = 0; i < n; ++i) {
            ++my_hist[data[i]];
        }

        #pragma omp for schedule(static)
        for (std::size_t b = 0; b < bins; ++b) {
            uint64_t total = 0;
            for (std::size_t t = 0; t < threads; ++t) {
                total += storage[t * blocks_per_thread].words[b];
            }
            hist[b] = total;
        }
    }
    return hist;
}