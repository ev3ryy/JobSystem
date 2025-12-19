#pragma once
#include <thread>

#include "Config.hpp"
#include "memory/RingBuffer.hpp"
#include "core/Job.hpp"

namespace job {
	class Scheduler;

	class Worker {
	public:
		Worker(Scheduler& scheduler, size_t workerID);
		~Worker();

		void Start();
		void Stop();
		void Push(Job* job);
		Job* Steal();
		size_t GetID() const { return workerID_; }
	private:
		void Run();
		Job* GetJob();

		Scheduler& scheduler_;
		size_t workerID_;
		std::thread thread_;
		std::atomic<bool> isRunning_;

		RingBuffer<WORKER_DEQUE_SIZE> jobDeque_;
	};
}