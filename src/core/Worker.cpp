#include <iostream>

#include "sync/Counter.hpp"
#include "core/Worker.hpp"
#include "core/Scheduler.hpp"
#include "core/Fiber.hpp"
#include "platform/Context.hpp"

namespace job {
	void DecreaseCounter(Counter* counter);

	extern thread_local Worker* t_CurrentWorker;
	extern thread_local Fiber* t_CurrentFiber;

	Worker::Worker(Scheduler& scheduler, size_t workerID)
		: scheduler_(scheduler), workerID_(workerID), isRunning_(false) {
	}

	Worker::~Worker() {
		Stop();
	}

	void Worker::Start() {
		isRunning_ = true;
		thread_ = std::thread(&Worker::Run, this);
	}

	void Worker::Stop() {
		if (isRunning_) {
			isRunning_ = false;
			if (thread_.joinable()) {
				thread_.join();
			}
		}
	}

	void Worker::Push(Job* job) {
		jobDeque_.Push(job);
	}

	Job* Worker::Steal() {
		return jobDeque_.Steal();
	}

	void Worker::Run() {
		t_CurrentWorker = this;

		Context mainContext = context::ConvertCurrentThread();

		while (isRunning_) {
			Job* job = GetJob();
			if (job) {
				Fiber* fiber = scheduler_.AcquireFiber();

				if (!fiber) {
					//std::cout << "Worker " << workerID_ << " OOF (Out Of Fibers)\n";
					std::this_thread::yield();
					scheduler_.KickJob(job);
					continue;
				}

				t_CurrentFiber = fiber;

				fiber->SetJob(job, mainContext);

				context::SwitchTo(fiber->GetContext());

				if (fiber->lockToRelease) {
					fiber->lockToRelease->Unlock();
					fiber->lockToRelease = nullptr;
				}

				t_CurrentFiber = nullptr;

				if (fiber->IsFinished()) {
					if (job->counter) {
						DecreaseCounter(job->counter);
					}

					scheduler_.jobPool_.Release(job);

					scheduler_.ReleaseFiber(fiber);
				}
				else {
				}
			}
			else {
				std::this_thread::yield();
				//CPU_PAUSE();
			}
		}
	}

	Job* Worker::GetJob() {
		Job* job = jobDeque_.Pop();
		if (job) return job;
		
		size_t workerCount = scheduler_.GetWorkerCount();
		bool stole = false;

		for (size_t i = 0; i < workerCount; ++i) {
			if(i == workerID_) continue;

			Worker* otherWorker = scheduler_.GetWorker(i);
			if (otherWorker) {
				job = otherWorker->Steal();
				if (job) return job;
			}
		}

		return nullptr;
	}
}