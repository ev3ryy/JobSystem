#include "demos/QuickSort.hpp"
#include "core/Scheduler.hpp"
#include "core/Job.hpp"
#include "sync/Counter.hpp"
#include <algorithm>
#include <iostream>

namespace job {
    void WaitForCounter(Counter* counter, int targetValue);

    namespace demo {
        struct QuickSortParams {
            int* array;
            long left;
            long right;
        };

        constexpr long THRESHOLD = 10000;

        void SerialQuickSort(int* array, long left, long right) {
            if (left >= right) return;

            int pivot = array[(left + right) / 2];
            long i = left;
            long j = right;

            while (i <= j) {
                while (array[i] < pivot) i++;
                while (array[j] > pivot) j--;
                if (i <= j) {
                    std::swap(array[i], array[j]);
                    i++;
                    j--;
                }
            }

            if (left < j) SerialQuickSort(array, left, j);
            if (i < right) SerialQuickSort(array, i, right);
        }

        void QuickSortJobFunc(Job* job) {
            QuickSortParams params;
            std::memcpy(&params, job->storage, sizeof(QuickSortParams));

            int* array = params.array;
            long left = params.left;
            long right = params.right;

            if (right - left <= THRESHOLD) {
                SerialQuickSort(array, left, right);
                return;
            }

            int pivot = array[(left + right) / 2];
            long i = left;
            long j = right;
            while (i <= j) {
                while (array[i] < pivot) i++;
                while (array[j] > pivot) j--;
                if (i <= j) {
                    std::swap(array[i], array[j]);
                    i++; j--;
                }
            }

            Counter* childCounter = g_Scheduler.AllocateCounter();
            if (!childCounter) {
                SerialQuickSort(array, left, j);
                SerialQuickSort(array, i, right);
                return;
            }
            childCounter->value.store(0);
            childCounter->firstWaitingFiber = nullptr;

            QuickSortParams leftParams = { array, left, j };
            QuickSortParams rightParams = { array, i, right };

            if (left < j) {
                childCounter->value++;
                Job* leftJob = g_Scheduler.AllocateJob();
                if (leftJob) {
                    leftJob->function = QuickSortJobFunc;
                    std::memcpy(leftJob->storage, &leftParams, sizeof(QuickSortParams));
                    leftJob->counter = childCounter;
                    g_Scheduler.KickJob(leftJob);
                }
                else {
                    childCounter->value--;
                    SerialQuickSort(array, left, j);
                }
            }

            if (i < right) {
                childCounter->value++;
                Job* rightJob = g_Scheduler.AllocateJob();
                if (rightJob) {
                    rightJob->function = QuickSortJobFunc;
                    std::memcpy(rightJob->storage, &rightParams, sizeof(QuickSortParams));
                    rightJob->counter = childCounter;
                    g_Scheduler.KickJob(rightJob);
                }
                else {
                    childCounter->value--;
                    SerialQuickSort(array, i, right);
                }
            }

            WaitForCounter(childCounter, 0);

            g_Scheduler.ReleaseCounter(childCounter);
        }

        void ParallelSort(int* array, long count) {
            Counter mainCounter(0);

            QuickSortParams rootParams = { array, 0, count - 1 };

            mainCounter.value = 1;

            Job* rootJob = g_Scheduler.AllocateJob();
            rootJob->function = QuickSortJobFunc;

            std::memcpy(rootJob->storage, &rootParams, sizeof(QuickSortParams));

            rootJob->counter = &mainCounter;

            g_Scheduler.KickJob(rootJob);

            while (mainCounter.value.load(std::memory_order_acquire) > 0) {
                CPU_PAUSE();
            }
        }
    }
}