#include <cassert>
#include <iostream>

#include "core/Scheduler.hpp"
#include "core/Worker.hpp"
#include "sync/Counter.hpp"
#include "Config.hpp"

namespace job {
	Scheduler g_Scheduler;

	thread_local Worker* t_CurrentWorker = nullptr;
	thread_local Fiber* t_CurrentFiber = nullptr;

	Scheduler::Scheduler() {
	}

	Scheduler::~Scheduler() {
		for (auto& worker : workers_) {
			worker->Stop();
		}
	}

	void Scheduler::Initialize() {
		std::vector<Fiber*> initialFibers;
		initialFibers.reserve(MAX_FIBERS);

		for (size_t i = 0; i < MAX_FIBERS; ++i) {
			Fiber* f = fiberPool_.Acquire();
			if (f) {
				f->Init(FIBER_STACK_SIZE);
				initialFibers.push_back(f);
			}
		}

		for (auto* f : initialFibers) {
			fiberPool_.Release(f);
		}

		unsigned int threads = std::thread::hardware_concurrency();
		if (threads == 0) threads = 1;
		size_t workerCount = (threads > 1) ? threads - 1 : 1;

		workers_.reserve(workerCount);
		for (size_t i = 0; i < workerCount; ++i) {
			workers_.push_back(std::make_unique<Worker>(*this, i));
			workers_[i]->Start();
		}
	}

	Fiber* Scheduler::AcquireFiber() {
		return fiberPool_.Acquire();
	}

	void Scheduler::ReleaseFiber(Fiber* fiber) {
		fiber->Reset();
		fiberPool_.Release(fiber);
	}

	void Scheduler::KickJob(Job* job) {
		if (t_CurrentWorker) {
			t_CurrentWorker->Push(job);
		}
		else {
			static std::atomic<size_t> nextWorker = 0;
			if (workers_.empty()) return;
			size_t idx = (nextWorker++) % workers_.size();
			workers_[idx]->Push(job);
		}
	}

	Job* Scheduler::AllocateJob() {
		return g_Scheduler.jobPool_.Acquire();
	}

	void WaitForCounter(Counter* counter, int targetValue) {
		if (counter->value.load(std::memory_order_acquire) == targetValue)
			return;

		assert(t_CurrentFiber != nullptr && "WaitForCounter called outside of a Fiber!");

		counter->lock.Lock();

		if (counter->value.load(std::memory_order_acquire) == targetValue) {
			counter->lock.Unlock();
			return;
		}

		t_CurrentFiber->nextWaitingFiber = counter->firstWaitingFiber;
		counter->firstWaitingFiber = t_CurrentFiber;

		t_CurrentFiber->lockToRelease = &counter->lock;

		context::SwitchTo(*t_CurrentFiber->GetReturnContext());
	}

	void DecreaseCounter(Counter* counter) {
		int newVal = counter->value.fetch_sub(1, std::memory_order_release) - 1;

		if (newVal == 0) {
			Fiber* waiter = nullptr;
			{
				ScopedLock lock(counter->lock);
				waiter = counter->firstWaitingFiber;
				counter->firstWaitingFiber = nullptr;
			}

			while (waiter) {
				Fiber* next = waiter->nextWaitingFiber;
				waiter->nextWaitingFiber = nullptr;

				Job* resumeJob = g_Scheduler.jobPool_.Acquire();

				while (!resumeJob) {
					//std::cout << "OOJ (Out Of Jobs) in DecreaseCounter\n";
					//CPU_PAUSE();
					std::this_thread::yield();
					resumeJob = g_Scheduler.jobPool_.Acquire();
				}

				resumeJob->counter = nullptr;

				resumeJob->function = [](Job* j) {
					Fiber* waitingFiber = (Fiber*)j->data;

					Fiber* resumerFiber = t_CurrentFiber;

					t_CurrentFiber = waitingFiber;

					waitingFiber->SetReturnContext(resumerFiber->GetContext());

					context::SwitchTo(waitingFiber->GetContext());

					t_CurrentFiber = resumerFiber;

					if (waitingFiber->IsFinished()) {
						Job* originalJob = waitingFiber->GetCurrentJob();
						if (originalJob->counter) {
							DecreaseCounter(originalJob->counter);
						}
						g_Scheduler.jobPool_.Release(originalJob);
						g_Scheduler.ReleaseFiber(waitingFiber);
					}
				};

				resumeJob->data = waiter;
				g_Scheduler.KickJob(resumeJob);

				waiter = next;
			}
		}
	}
}