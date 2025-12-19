#pragma once

namespace job {
    constexpr size_t FIBER_STACK_SIZE = 64 * 1024;
    constexpr size_t MAX_FIBERS = 65536;
    constexpr size_t MAX_JOBS = 128000;
    constexpr size_t WORKER_DEQUE_SIZE = 16384;
}