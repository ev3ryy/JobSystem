#include "platform/Context.hpp"
#ifdef _WIN32
#include <Windows.h>
#include <cassert>

namespace job::context {
	Context Create(size_t stackSize, FiberEntryPoint entry, void* param) {
		Context ctx;
		ctx.fiberHandle = ::CreateFiber(stackSize, (LPFIBER_START_ROUTINE)entry, param);
		ctx.isThreadFiber = false;

		assert(ctx.fiberHandle != nullptr && "Failed to create fiber via WinAPI");
		return ctx;
	}

	void Delete(Context& ctx) {
		if (ctx.fiberHandle) {
			if (!ctx.isThreadFiber) {
				::DeleteFiber(ctx.fiberHandle);
			}
			ctx.fiberHandle = nullptr;
		}
	}

	void SwitchTo(Context& targetContext) {
		assert(targetContext.fiberHandle != nullptr);
		::SwitchToFiber(targetContext.fiberHandle);
	}

	Context ConvertCurrentThread() {
		Context ctx;
		ctx.fiberHandle = ::ConvertThreadToFiber(nullptr);
		ctx.isThreadFiber = true;

		assert(ctx.fiberHandle != nullptr && "Failed to convert thread to fiber");
		return ctx;
	}
}

#endif // PLATFORM_WINDOWS