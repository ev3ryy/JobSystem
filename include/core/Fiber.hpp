#pragma once
#include "platform/Context.hpp"
#include "core/Job.hpp"

namespace job {
	class Fiber {
	public:
		Fiber();
		~Fiber();

		void Init(size_t stackSize);
		void SetJob(Job* job, Context returnContext);
		Context& GetContext() { return context_; }
		Context* GetReturnContext() { return &returnContext_; }
		Job* GetCurrentJob() const { return currentJob_; }
		static void FiberEntryPoint(void* param);

		bool IsFinished() const { return isFinished_; }
		void MarkFinished() { isFinished_ = true; }
		void SetReturnContext(Context ctx) { returnContext_ = ctx; }
		void Reset() {
			isFinished_ = false;
			nextWaitingFiber = nullptr;
			currentJob_ = nullptr;
		}

		Fiber* nextWaitingFiber = nullptr;
		class SpinLock* lockToRelease = nullptr;
	private:
		Context context_;
		Context returnContext_;
		Job* currentJob_;
		bool isFinished_ = false;
	};
}