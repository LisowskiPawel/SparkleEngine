// Thread identity: names threads for tools and keeps thread-affine objects on the thread that owns them.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <source_location>
#include <string>
#include <thread>

namespace Threading
{
	// Sets the native thread name used by debuggers and profilers.
	SPARKLE_CORE_API void SetCurrentThreadRole(const wchar_t* role) noexcept;

	class SPARKLE_CORE_API OwnerThread final
	{
	public:
		explicit OwnerThread(std::string ownerDescription) noexcept;

		OwnerThread(const OwnerThread&) = delete;
		OwnerThread& operator=(const OwnerThread&) = delete;

		void AssertAccess(std::source_location location = std::source_location::current()) const noexcept;

	private:
		std::thread::id m_thread = std::this_thread::get_id();
		std::string m_ownerDescription;
	};
}
