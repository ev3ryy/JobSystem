#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>

namespace job {
	struct Counter;

	using JobFunction = void(*)(struct Job* job);

	struct Job {
		JobFunction function = nullptr;
		Counter* counter = nullptr;
		union {
			void* data;
			uint64_t storage[4];
		};
	};
}