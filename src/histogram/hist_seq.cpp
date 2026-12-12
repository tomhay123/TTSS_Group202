#include "histogram.hpp"

#include <cstddef>
#include <stdexcept>

std::vector<uint64_t> hist_seq(const std::vector<uint32_t>& data, uint32_t num_bins) {
    if (num_bins == 0) {
        throw std::invalid_argument("hist_seq: num_bins must be > 0");
    }

    std::vector<uint64_t> hist(num_bins, 0);
    const std::size_t n = data.size();

    for (std::size_t i = 0; i < n; ++i) {
        ++hist[data[i]];
    }

    return hist;
}
