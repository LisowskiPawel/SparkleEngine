// Thread identity: names threads for tools and keeps thread-affine objects on the thread that owns them.

#include "PCH.h"

#include "Core/Public/Threading/ThreadOwnership.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"

#include <utility>

namespace Threading
{
	SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogThreadOwnership, "Threading.Ownership");

	void SetCurrentThreadRole(const wchar_t* role) noexcept
	{
		const auto currentThread = GetCurrentThread();
		SetThreadDescription(currentThread, role);
	}

	OwnerThread::OwnerThread(std::string ownerDescription) noexcept :
		m_ownerDescription("Thread-affinity violation: " + std::move(ownerDescription))
	{
	}

	void OwnerThread::AssertAccess(std::source_location location) const noexcept
	{
		const bool bGetIdMatches = std::this_thread::get_id() == m_thread;
		if (bGetIdMatches)
		{
			return;
		}

		Diagnostics::Fatal(LogThreadOwnership, location.file_name(), location.line(), m_ownerDescription);
	}
}
