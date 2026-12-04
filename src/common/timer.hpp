#ifndef COMMON_TIMER_HPP
#define COMMON_TIMER_HPP
#include <omp.h>

class Timer {
public:
    Timer() : start_time_(0.0), elapsed_sec_(0.0) {}

    void start() {
        start_time_ = omp_get_wtime();
    }

    double stop() {
        elapsed_sec_ = omp_get_wtime() - start_time_;
        return elapsed_sec_;
    }

    double elapsed_seconds() const {
        return elapsed_sec_;
    }

    double elapsed_ms() const {
        return elapsed_sec_ * 1000.0;
    }

private:
    double start_time_;
    double elapsed_sec_;
};
#endif 
