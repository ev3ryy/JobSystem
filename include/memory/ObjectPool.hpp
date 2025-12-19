#pragma once
#include <vector>
#include <cassert>
#include "sync/SpinLock.hpp"

namespace job {
	template <typename T, size_t Capacity>
	class ObjectPool {
	public:
		ObjectPool() {
			pool_.reserve(Capacity);
			for (size_t i = 0; i < Capacity; ++i) {
				pool_.emplace_back();
				freeIndices_.push_back(i);
			}
		}

		T* Acquire() {
			ScopedLock lock(lock_);
			if (freeIndices_.empty()) {
				return nullptr; // Pool exhausted
			}

			size_t idx = freeIndices_.back();
			freeIndices_.pop_back();
			return &pool_[idx];
		}

		void Release(T* obj) {
			std::ptrdiff_t offset = obj - pool_.data();
			assert(offset >= 0 && offset < (std::ptrdiff_t)Capacity && "Object doesn`t belong to this pool");
			ScopedLock lock(lock_);
			freeIndices_.push_back(static_cast<size_t>(offset));
		}

	private:
		std::vector<T> pool_;
		std::vector<size_t> freeIndices_;
		SpinLock lock_;
	};
}