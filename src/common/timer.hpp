#ifndef COMMON_TIMER_HPP
#define COMMON_TIMER_HPP
#include <chrono>

class Timer {
public:
    Timer() : start_time_(), elapsed_sec_(0.0) {}

    void start() {
        start_time_ = std::chrono::steady_clock::now();
    }

    double stop() {
        auto end_time = std::chrono::steady_clock::now();
        elapsed_sec_ = std::chrono::duration<double>(end_time - start_time_).count();
        return elapsed_sec_;
    }

    double elapsed_seconds() const {
        return elapsed_sec_;
    }

    double elapsed_ms() const {
        return elapsed_sec_ * 1000.0;
    }

private:
    std::chrono::steady_clock::time_point start_time_;
    double elapsed_sec_;
};
#endif