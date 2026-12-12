#ifndef COMMON_DATA_GEN_HPP
#define COMMON_DATA_GEN_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

struct PgmImage {
    std::size_t width = 0;
    std::size_t height = 0;
    uint32_t max_val = 255;
    std::vector<uint32_t> pixels;
};

inline std::vector<uint32_t> generate_histogram_data(
    std::size_t n,
    uint32_t num_bins,
    const std::string& dist_type,
    uint64_t seed = 202) {
    if (num_bins == 0) {
        throw std::invalid_argument("num_bins must be > 0");
    }

    std::vector<uint32_t> data(n);
    std::mt19937_64 rng(seed);

    if (dist_type == "uniform") {
        std::uniform_int_distribution<uint32_t> dist(0, num_bins - 1);
        for (std::size_t i = 0; i < n; ++i) {
            data[i] = dist(rng);
        }
    } else if (dist_type == "normal") {
        double mean = num_bins / 2.0;
        double stddev = std::max(1.0, num_bins / 10.0);
        std::normal_distribution<double> dist(mean, stddev);
        for (std::size_t i = 0; i < n; ++i) {
            long long v = std::llround(dist(rng));
            if (v < 0) v = 0;
            if (v >= static_cast<long long>(num_bins)) v = num_bins - 1;
            data[i] = static_cast<uint32_t>(v);
        }
    } else if (dist_type == "skewed") {
        std::uniform_real_distribution<double> udist(0.0, 1.0);
        for (std::size_t i = 0; i < n; ++i) {
            double u = udist(rng);
            double v = u * u * u * u * u;
            uint32_t b = static_cast<uint32_t>(v * num_bins);
            if (b >= num_bins) b = num_bins - 1;
            data[i] = b;
        }
    } else if (dist_type == "hotspot") {
        std::uniform_int_distribution<int> pct(0, 99);
        std::uniform_int_distribution<uint32_t> ubin(0, num_bins - 1);
        for (std::size_t i = 0; i < n; ++i) {
            data[i] = (pct(rng) < 95) ? 0U : ubin(rng);
        }
    } else {
        throw std::invalid_argument("unknown dist_type: " + dist_type);
    }

    return data;
}

inline PgmImage load_pgm_as_bins(const std::string& path, uint32_t num_bins) {
    if (num_bins == 0) {
        throw std::invalid_argument("num_bins must be > 0");
    }

    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) {
        throw std::runtime_error("cannot open PGM file: " + path);
    }

    std::string magic;
    PgmImage img;
    ifs >> magic >> img.width >> img.height >> img.max_val;
    if (magic != "P5" || img.max_val >= 256) {
        throw std::runtime_error("only 8-bit P5 PGM is supported: " + path);
    }
    ifs.get();

    std::size_t total = img.width * img.height;
    std::vector<uint8_t> raw(total);
    ifs.read(reinterpret_cast<char*>(raw.data()), static_cast<std::streamsize>(total));

    img.pixels.resize(total);
    uint64_t denom = static_cast<uint64_t>(img.max_val) + 1ULL;
    for (std::size_t i = 0; i < total; ++i) {
        uint32_t b = static_cast<uint32_t>((static_cast<uint64_t>(raw[i]) * num_bins) / denom);
        if (b >= num_bins) b = num_bins - 1;
        img.pixels[i] = b;
    }

    return img;
}

#endif
