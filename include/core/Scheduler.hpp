#pragma once

#include "Config.hpp"
#include "core/Worker.hpp"
#include "memory/ObjectPool.hpp"
#include "core/Fiber.hpp"
#include "sync/Counter.hpp"

namespace job {
	class Scheduler {
	public:
		Scheduler();
		~Scheduler();

		void Initialize();
		void Run(JobFunction entryPoint, void* args);

		Fiber* AcquireFiber();
		void ReleaseFiber(Fiber* fiber);

		Counter* AllocateCounter() { return counterPool_.Acquire(); }
		void ReleaseCounter(Counter* c) { counterPool_.Release(c); }

		size_t GetWorkerCount() const { return workers_.size(); }
		Worker* GetWorker(size_t index) { return workers_[index].get(); }

		Job* AllocateJob();

		void KickJob(Job* job);

		ObjectPool<Fiber, MAX_FIBERS> fiberPool_;
		ObjectPool<Job, MAX_JOBS> jobPool_;
		ObjectPool<Counter, MAX_JOBS> counterPool_;
	private:
		std::vector<std::unique_ptr<Worker>> workers_;
	};

	extern Scheduler g_Scheduler;
}