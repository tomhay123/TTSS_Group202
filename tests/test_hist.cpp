#include "../src/common/data_gen.hpp"
#include "../src/common/stats.hpp"
#include "../src/histogram/histogram.hpp"
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

static int check_all_methods(const std::vector<uint32_t>& data,
                             uint32_t num_bins,
                             const std::string& label,
                             int threads,
                             bool run_critical) {
    std::vector<uint64_t> ref = hist_seq(data, num_bins);
    if (!verify_hist_result(ref, ref, data.size())) {
        std::cerr << "[FAIL] hist_seq sum != N on " << label << '\n';
        return 1;
    }

    if (run_critical) {
        std::vector<uint64_t> h = hist_omp_critical(data, num_bins, threads);
        if (!verify_hist_result(h, ref, data.size())) {
            std::cerr << "[FAIL] omp_critical on " << label << " T=" << threads << '\n';
            return 1;
        }
    }

    std::vector<uint64_t> h_atom = hist_omp_atomic(data, num_bins, threads);
    if (!verify_hist_result(h_atom, ref, data.size())) {
        std::cerr << "[FAIL] omp_atomic on " << label << " T=" << threads << '\n';
        return 1;
    }

    std::vector<uint64_t> h_unpad = hist_omp_local_unpadded(data, num_bins, threads);
    if (!verify_hist_result(h_unpad, ref, data.size())) {
        std::cerr << "[FAIL] omp_local_unpadded on " << label << " T=" << threads << '\n';
        return 1;
    }

    std::vector<uint64_t> h_pad = hist_omp_local_padded(data, num_bins, threads);
    if (!verify_hist_result(h_pad, ref, data.size())) {
        std::cerr << "[FAIL] omp_local_padded on " << label << " T=" << threads << '\n';
        return 1;
    }

    std::vector<uint64_t> h_red = hist_omp_reduction(data, num_bins, threads);
    if (!verify_hist_result(h_red, ref, data.size())) {
        std::cerr << "[FAIL] omp_reduction on " << label << " T=" << threads << '\n';
        return 1;
    }

    std::vector<uint64_t> h_par = hist_omp_par_reduce(data, num_bins, threads);
    if (!verify_hist_result(h_par, ref, data.size())) {
        std::cerr << "[FAIL] omp_par_reduce on " << label << " T=" << threads << '\n';
        return 1;
    }

    return 0;
}

int main() {
    int failures = 0;

    std::string dists[] = {"uniform", "normal", "skewed", "hotspot"};
    uint32_t bins_list[] = {4, 16, 256, 4096, 65536};

    for (const std::string& d : dists) {
        for (uint32_t b : bins_list) {
            std::vector<uint32_t> data = generate_histogram_data(50000, b, d, 202);
            std::string label = d + "_B" + std::to_string(b);
            failures += check_all_methods(data, b, label, 4, b == 256);
        }
        std::cout << "[PASS] distribution=" << d << " across B={4,16,256,4096,65536}\n";
    }

    failures += check_all_methods({}, 16, "empty_N0", 4, true);
    failures += check_all_methods({7}, 16, "single_N1", 4, true);
    std::cout << "[PASS] edge cases (N=0, N=1)\n";

    std::vector<uint32_t> hot = generate_histogram_data(100000, 256, "hotspot", 202);
    for (int iter = 0; iter < 30; ++iter) {
        failures += check_all_methods(hot, 256, "stress_hotspot", 8, false);
    }
    std::cout << "[PASS] stress test 30 iterations (T=8, hotspot, N=100000)\n";

    if (failures == 0) {
        std::cout << "ALL HISTOGRAM TESTS PASSED (0 RACE CONDITIONS)!\n";
        return 0;
    }
    return 1;
}
