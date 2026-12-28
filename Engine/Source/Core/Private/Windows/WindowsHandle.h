// Scoped ownership of Windows kernel handles.

#pragma once

#include <Windows.h>
#include <memory>

namespace Windows
{
	struct CloseNativeHandle final
	{
		void operator()(HANDLE handle) const noexcept { CloseHandle(handle); }
	};

	using Handle = std::unique_ptr<void, CloseNativeHandle>;

	inline Handle OwnHandle(HANDLE handle) noexcept
	{
		auto ownHandle = Handle(handle == INVALID_HANDLE_VALUE ? nullptr : handle);
		return ownHandle;
	}
}
