#ifndef HISTOGRAM_HPP
#define HISTOGRAM_HPP

#include <cstdint>
#include <vector>

std::vector<uint64_t> hist_seq(const std::vector<uint32_t>& data, uint32_t num_bins);

std::vector<uint64_t> hist_omp_critical(const std::vector<uint32_t>& data,
                                        uint32_t num_bins,
                                        int num_threads);

std::vector<uint64_t> hist_omp_atomic(const std::vector<uint32_t>& data,
                                      uint32_t num_bins,
                                      int num_threads);

std::vector<uint64_t> hist_omp_local_unpadded(const std::vector<uint32_t>& data,
                                              uint32_t num_bins,
                                              int num_threads);

std::vector<uint64_t> hist_omp_local_padded(const std::vector<uint32_t>& data,
                                            uint32_t num_bins,
                                            int num_threads);

std::vector<uint64_t> hist_omp_reduction(const std::vector<uint32_t>& data,
                                         uint32_t num_bins,
                                         int num_threads);

std::vector<uint64_t> hist_omp_par_reduce(const std::vector<uint32_t>& data,
                                          uint32_t num_bins,
                                          int num_threads);

#endif
