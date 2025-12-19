#pragma once
#include <atomic>
#include <thread>

#if defined(_MSC_VER)
	#include <immintrin.h>
	#define CPU_PAUSE() _mm_pause()
#else
	#define CPU_PAUSE() __builtin_ia32_pause()
#endif

namespace job {
	class SpinLock {
	public:
		void Lock() noexcept {
			while (true) {
				// try to acquire the lock (Test and Set)
				if (!flag.test_and_set(std::memory_order_acquire)) {
					return;
				}

				// waiting (spin)
				while (flag.test(std::memory_order_relaxed)) {
					CPU_PAUSE();
				}
			}
		}

		void Unlock() noexcept {
			flag.clear(std::memory_order_release);
		}

	private:
		std::atomic_flag flag = ATOMIC_FLAG_INIT;
	};

	// RAII
	class ScopedLock {
	public:
		explicit ScopedLock(SpinLock& lock) : lock_(lock) { lock_.Lock(); }
		~ScopedLock() { lock_.Unlock(); }
	private:
		SpinLock& lock_;
	};
}