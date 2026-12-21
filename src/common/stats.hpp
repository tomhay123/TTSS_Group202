#ifndef COMMON_STATS_HPP
#define COMMON_STATS_HPP
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

struct SummaryStats {
    double median = 0.0;
    double min_val = 0.0;
    double max_val = 0.0;
    double iqr = 0.0;
    double mean = 0.0;
    double stddev = 0.0;
};

inline bool verify_dot_result(double got, double ref, double tol = 1e-9) {
    double abs_err = std::fabs(got - ref);
    double rel_err = abs_err / std::max(1.0, std::fabs(ref));
    return rel_err <= tol;
}

inline bool verify_hist_result(const std::vector<uint64_t>& got,
                               const std::vector<uint64_t>& ref,
                               std::size_t expected_total) {
    if (got.size() != ref.size()) {
        return false;
    }
    uint64_t sum = 0;
    for (std::size_t i = 0; i < got.size(); ++i) {
        if (got[i] != ref[i]) {
            return false;
        }
        sum += got[i];
    }
    return sum == static_cast<uint64_t>(expected_total);
}

inline double compute_speedup(double t_seq, double t_par) {
    return (t_par > 0.0) ? (t_seq / t_par) : 0.0;
}

inline double compute_efficiency(double speedup, int threads) {
    return (threads > 0) ? (speedup / threads) : 0.0;
}

inline double compute_cost(double t_par, int threads) {
    return t_par * threads;
}

inline double percentile_sorted(const std::vector<double>& sorted, double p) {
    if (sorted.empty()) return 0.0;
    if (sorted.size() == 1) return sorted[0];
    double idx = p * static_cast<double>(sorted.size() - 1);
    std::size_t lo = static_cast<std::size_t>(std::floor(idx));
    std::size_t hi = static_cast<std::size_t>(std::ceil(idx));
    double frac = idx - static_cast<double>(lo);
    return sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
}

inline SummaryStats compute_summary(const std::vector<double>& values) {
    SummaryStats s;
    if (values.empty()) return s;

    std::vector<double> sorted = values;
    std::sort(sorted.begin(), sorted.end());

    s.min_val = sorted.front();
    s.max_val = sorted.back();
    s.median = percentile_sorted(sorted, 0.50);
    s.iqr = percentile_sorted(sorted, 0.75) - percentile_sorted(sorted, 0.25);

    double sum = 0.0;
    for (std::size_t i = 0; i < values.size(); ++i) {
        sum += values[i];
    }
    s.mean = sum / static_cast<double>(values.size());

    double var = 0.0;
    for (std::size_t i = 0; i < values.size(); ++i) {
        double d = values[i] - s.mean;
        var += d * d;
    }
    s.stddev = std::sqrt(var / static_cast<double>(values.size()));
    return s;
}
#endif
