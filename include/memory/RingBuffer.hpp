#pragma once
#include <vector>

#include "sync/SpinLock.hpp"
#include "core/Job.hpp"

namespace job {
	template<size_t Capacity>
	class RingBuffer {
	public:
		RingBuffer() : mask_(Capacity - 1), head_(0), tail_(0) {
			static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be power of 2");
			buffer_.resize(Capacity);
		}

		void Push(Job* job) {
			ScopedLock lock(lock_);
			buffer_[tail_ & mask_] = job;
			tail_++;
		}

		Job* Pop() {
			ScopedLock lock(lock_);
			if (head_ >= tail_) return nullptr;
			tail_--;
			return buffer_[tail_ & mask_];
		}

		Job* Steal() {
			ScopedLock lock(lock_);
			if (head_ >= tail_) return nullptr;
			Job* job = buffer_[head_ & mask_];
			head_++;
			return job;
		}

		bool IsEmpty() const {
			return head_ >= tail_;
		}

	private:
		std::vector<Job*> buffer_;
		size_t mask_;

		long long head_;
		long long tail_;

		SpinLock lock_;
	};
}