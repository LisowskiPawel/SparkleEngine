#pragma once

#ifndef NOMINMAX
  #define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
#endif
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
		return Handle(handle == INVALID_HANDLE_VALUE ? nullptr : handle);
	}
}
