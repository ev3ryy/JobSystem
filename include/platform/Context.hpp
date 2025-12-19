#pragma once

namespace job {
	using FiberEntryPoint = void(*)(void* param);

	struct Context {
		void* fiberHandle = nullptr;
		bool isThreadFiber = false;

		bool IsValid() const { return fiberHandle != nullptr; }
	};

	namespace context {
		// create a new fiber
		Context Create(size_t stackSize, FiberEntryPoint entry, void* param);

		// delete a fiber
		void Delete(Context& ctx);

		// switch to another fiber
		void SwitchTo(Context& targetContext);

		// convert the current OS thread to a fiber
		Context ConvertCurrentThread();
	}
}