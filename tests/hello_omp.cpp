#include <iostream>
#include <omp.h>

int main() {
    int max_threads = omp_get_max_threads();
    std::cout << "OpenMP Max Threads: " << max_threads << "\n";

    #pragma omp parallel
    {
        int tid = omp_get_thread_num();
        int nthreads = omp_get_num_threads();
        #pragma omp critical
        {
            std::cout << "Hello from thread " << tid << " / " << nthreads << "\n";
        }
    }
    return 0;
}
