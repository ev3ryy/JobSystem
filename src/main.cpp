#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include <algorithm>
#include <cstring>
#include <iomanip>

#include "core/Scheduler.hpp"
#include "demos/QuickSort.hpp"

bool VerifySort(const int* array, long count) {
    for (long i = 0; i < count - 1; ++i) {
        if (array[i] > array[i + 1]) {
            return false;
        }
    }
    return true;
}

int main() {
    std::cout << "=== Job System Performance Test ===\n";

    job::g_Scheduler.Initialize();
    std::cout << "Scheduler initialized. Workers: " << job::g_Scheduler.GetWorkerCount() << "\n";

    const long DATA_SIZE = 10000000;
    std::cout << "Allocating memory for " << DATA_SIZE << " integers (" << (DATA_SIZE * sizeof(int) / 1024 / 1024) << " MB)...\n";

    int* dataSerial = new int[DATA_SIZE];
    int* dataParallel = new int[DATA_SIZE];

    std::cout << "Generating random data...\n";
    std::mt19937 rng(1337);
    std::uniform_int_distribution<int> dist(0, 100000000);

    for (long i = 0; i < DATA_SIZE; ++i) {
        dataSerial[i] = dist(rng);
    }

    std::memcpy(dataParallel, dataSerial, DATA_SIZE * sizeof(int));
    std::cout << "Data generated and copied.\n\n";

    std::cout << "--- Starting std::sort (Single Thread) ---\n";
    auto startSerial = std::chrono::high_resolution_clock::now();

    std::sort(dataSerial, dataSerial + DATA_SIZE);

    auto endSerial = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diffSerial = endSerial - startSerial;
    std::cout << ">> std::sort completed in: " << std::fixed << std::setprecision(4) << diffSerial.count() << " seconds.\n\n";

    std::cout << "--- Starting Job System ParallelSort (" << job::g_Scheduler.GetWorkerCount() << " threads) ---\n";
    auto startParallel = std::chrono::high_resolution_clock::now();

    job::demo::ParallelSort(dataParallel, DATA_SIZE);

    auto endParallel = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diffParallel = endParallel - startParallel;
    std::cout << ">> ParallelSort completed in: " << std::fixed << std::setprecision(4) << diffParallel.count() << " seconds.\n\n";

    std::cout << "=== Results ===\n";

    std::cout << "Verifying Serial Sort... ";
    if (VerifySort(dataSerial, DATA_SIZE)) std::cout << "[OK]\n"; else std::cout << "[FAILED]\n";

    std::cout << "Verifying Parallel Sort... ";
    if (VerifySort(dataParallel, DATA_SIZE)) std::cout << "[OK]\n"; else std::cout << "[FAILED]\n";

    if (diffParallel.count() > 0) {
        double speedup = diffSerial.count() / diffParallel.count();
        std::cout << "Speedup Factor: " << speedup << "x\n";
    }

    delete[] dataSerial;
    delete[] dataParallel;

    return 0;
}