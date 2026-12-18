#pragma once

#ifndef NOMINMAX
  #define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <boost/scope/unique_resource.hpp>

namespace Windows
{
	struct HandleTraits final
	{
		static HANDLE make_default() noexcept { return nullptr; }

		static bool is_allocated(HANDLE handle) noexcept { return handle != nullptr && handle != INVALID_HANDLE_VALUE; }

		void operator()(HANDLE handle) const noexcept { CloseHandle(handle); }
	};

	using Handle = boost::scope::unique_resource<HANDLE, HandleTraits, HandleTraits>;
}
