#include "histogram.hpp"
#include "../common/data_gen.hpp"
#include "../common/timer.hpp"
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

static std::string get_schedule_label() {
    const char* env = std::getenv("OMP_SCHEDULE");
    return (env && *env) ? std::string(env) : std::string("static");
}

static bool verify_hist(const std::vector<uint64_t>& got,
                        const std::vector<uint64_t>& ref,
                        std::size_t expected_total) {
    if (got.size() != ref.size()) return false;
    uint64_t sum = 0;
    for (std::size_t i = 0; i < got.size(); ++i) {
        if (got[i] != ref[i]) return false;
        sum += got[i];
    }
    return sum == static_cast<uint64_t>(expected_total);
}

static std::vector<uint64_t> run_hist_once(const std::string& method,
                                           const std::vector<uint32_t>& data,
                                           uint32_t num_bins,
                                           int threads) {
    if (method == "seq") return hist_seq(data, num_bins);
    if (method == "omp_critical") return hist_omp_critical(data, num_bins, threads);
    if (method == "omp_local_unpadded") return hist_omp_local_unpadded(data, num_bins, threads);
    if (method == "omp_local_padded") return hist_omp_local_padded(data, num_bins, threads);
    if (method == "omp_reduction") return hist_omp_reduction(data, num_bins, threads);
#ifdef HAS_HIST_ATOMIC
    if (method == "omp_atomic") return hist_omp_atomic(data, num_bins, threads);
#endif
#ifdef HAS_HIST_PAR_REDUCE
    if (method == "omp_par_reduce") return hist_omp_par_reduce(data, num_bins, threads);
#endif
    throw std::invalid_argument("unknown method: " + method);
}

static void measure_method(const std::string& method,
                           const std::vector<uint32_t>& data,
                           uint32_t num_bins,
                           const std::string& dist_label,
                           int threads,
                           int runs,
                           double init_ms,
                           double io_ms,
                           const std::vector<uint64_t>& ref_hist,
                           const std::string& sched) {
    std::vector<uint64_t> warmup = run_hist_once(method, data, num_bins, threads);
    if (!verify_hist(warmup, ref_hist, data.size())) {
        throw std::runtime_error("verification FAILED: " + method);
    }

    Timer t_comp;
    for (int r = 1; r <= runs; ++r) {
        t_comp.start();
        std::vector<uint64_t> out = run_hist_once(method, data, num_bins, threads);
        t_comp.stop();

        if (!verify_hist(out, ref_hist, data.size())) {
            throw std::runtime_error("verification FAILED: " + method);
        }

        double compute_ms = t_comp.elapsed_ms();
        double total_ms = init_ms + io_ms + compute_ms;
        double cost_ms = compute_ms * threads;

        std::cout << method << ',' << data.size() << ',' << num_bins << ','
                  << dist_label << ',' << threads << ',' << sched << ',' << r << ','
                  << std::fixed << std::setprecision(4)
                  << init_ms << ',' << io_ms << ',' << compute_ms << ','
                  << total_ms << ',' << cost_ms << ",1\n";
    }
}

int main(int argc, char* argv[]) {
    std::size_t n = 10000000ULL;
    uint32_t num_bins = 256;
    std::string dist_type = "uniform";
    int threads = 4;
    int runs = 5;
    std::string filter = "all";
    std::string image_path;

    int pos = 0;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--method" && i + 1 < argc) {
            filter = argv[++i];
        } else if (arg == "--image" && i + 1 < argc) {
            image_path = argv[++i];
        } else {
            ++pos;
            if (pos == 1) n = static_cast<std::size_t>(std::stoull(arg));
            else if (pos == 2) num_bins = static_cast<uint32_t>(std::stoul(arg));
            else if (pos == 3) dist_type = arg;
            else if (pos == 4) threads = std::stoi(arg);
            else if (pos == 5) runs = std::stoi(arg);
        }
    }

    std::vector<uint32_t> data;
    double init_ms = 0.0;
    double io_ms = 0.0;
    std::string dist_label = dist_type;

    if (!image_path.empty()) {
        Timer t_io;
        t_io.start();
        PgmImage img = load_pgm_as_bins(image_path, num_bins);
        t_io.stop();
        io_ms = t_io.elapsed_ms();
        data = std::move(img.pixels);
        n = data.size();
        dist_label = "pgm_image";
    } else {
        Timer t_init;
        t_init.start();
        data = generate_histogram_data(n, num_bins, dist_type, 202);
        t_init.stop();
        init_ms = t_init.elapsed_ms();
    }

    std::vector<uint64_t> ref_hist = hist_seq(data, num_bins);
    std::string sched = get_schedule_label();
    if (sched.find(',') != std::string::npos) sched = "\"" + sched + "\"";
    bool run_all = (filter == "all");
    bool run_fast = (filter == "fast");

    if ((run_all || run_fast || filter == "seq") && (threads == 1 || filter == "seq")) {
        measure_method("seq", data, num_bins, dist_label, 1, runs, init_ms, io_ms, ref_hist, "serial");
    }
    if ((run_all || filter == "omp_critical") && n <= 20000000ULL) {
        measure_method("omp_critical", data, num_bins, dist_label, threads, runs, init_ms, io_ms, ref_hist, "static");
    }
#ifdef HAS_HIST_ATOMIC
    if (run_all || run_fast || filter == "omp_atomic") {
        measure_method("omp_atomic", data, num_bins, dist_label, threads, runs, init_ms, io_ms, ref_hist, "static");
    }
#endif
    if (run_all || run_fast || filter == "omp_local_unpadded") {
        measure_method("omp_local_unpadded", data, num_bins, dist_label, threads, runs, init_ms, io_ms, ref_hist, "static");
    }
    if (run_all || run_fast || filter == "omp_local_padded") {
        measure_method("omp_local_padded", data, num_bins, dist_label, threads, runs, init_ms, io_ms, ref_hist, sched);
    }
    if (run_all || run_fast || filter == "omp_reduction") {
        measure_method("omp_reduction", data, num_bins, dist_label, threads, runs, init_ms, io_ms, ref_hist, sched);
    }
#ifdef HAS_HIST_PAR_REDUCE
    if (run_all || run_fast || filter == "omp_par_reduce") {
        measure_method("omp_par_reduce", data, num_bins, dist_label, threads, runs, init_ms, io_ms, ref_hist, "static");
    }
#endif
    return 0;
}
