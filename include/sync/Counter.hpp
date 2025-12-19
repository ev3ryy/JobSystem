#pragma once
#include "sync/SpinLock.hpp"
#include "core/Fiber.hpp"

namespace job {
	struct Counter {
		std::atomic<int> value{ 0 };

		Fiber* firstWaitingFiber = nullptr;
		SpinLock lock;

		Counter() = default;

		explicit Counter(int initialValue)
			: value(initialValue), firstWaitingFiber(nullptr) {
		}

		Counter(const Counter& other)
			: value(other.value.load())
			, firstWaitingFiber(other.firstWaitingFiber)
		{
		}
	};
}