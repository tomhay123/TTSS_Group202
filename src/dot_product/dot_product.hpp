#ifndef DOT_PRODUCT_HPP
#define DOT_PRODUCT_HPP
#include <vector>

double dot_seq(const std::vector<double>& a, const std::vector<double>& b);
double dot_omp_manual_unpadded(const std::vector<double>& a, const std::vector<double>& b, int num_threads);
double dot_omp_manual_padded(const std::vector<double>& a, const std::vector<double>& b, int num_threads);

#endif