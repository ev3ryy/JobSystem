#include "core/Fiber.hpp"
#include <cassert>

namespace job {
	Fiber::Fiber()
		: currentJob_(nullptr) {
	}

	Fiber::~Fiber() {
		context::Delete(context_);
	}

	void Fiber::Init(size_t stackSize) {
		context_ = context::Create(stackSize, Fiber::FiberEntryPoint, this);
	}

	void Fiber::SetJob(Job* job, Context returnContext) {
		assert(job != nullptr);
		
		currentJob_ = job;
		returnContext_ = returnContext;
		isFinished_ = false;
	}

	void Fiber::FiberEntryPoint(void* param) {
		Fiber* self = static_cast<Fiber*>(param);

		while (true) {
			if (self->currentJob_) {
				Job* job = self->currentJob_;

				if (job->function) {
					job->function(job);
				}

				self->isFinished_ = true;
			}

			context::SwitchTo(self->returnContext_);
		}
	}
}