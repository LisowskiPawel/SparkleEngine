#include "PCH.h"

#include "Diagnostics/RhiDiagnosticsComposition.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "Diagnostics/GpuCrash/GpuCrashSession.h"
#endif

#include <utility>

class RhiDiagnosticsComposition final : public RenderDiagnostics
{
public:
	RhiDiagnosticsComposition(
	    std::unique_ptr<RenderObjectDiagnostics> objectDiagnostics,
	    std::unique_ptr<RenderTimingDiagnostics> timingDiagnostics,
	    std::unique_ptr<RenderMessageDiagnostics> messageDiagnostics,
	    std::unique_ptr<RenderMemoryDiagnostics> memoryDiagnostics) noexcept :
	    m_objectDiagnostics(std::move(objectDiagnostics)),
	    m_timingDiagnostics(std::move(timingDiagnostics)),
	    m_messageDiagnostics(std::move(messageDiagnostics)),
	    m_memoryDiagnostics(std::move(memoryDiagnostics))
	{
	}

	bool RequiresBaselineScopes() const noexcept override
	{
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
		return GpuCrashSession::Current() != nullptr;
#else
		return false;
#endif
	}

	RenderObjectDiagnostics& GetObjectDiagnostics() noexcept override { return *m_objectDiagnostics; }

	const RenderObjectDiagnostics& GetObjectDiagnostics() const noexcept override { return *m_objectDiagnostics; }

	RenderTimingDiagnostics* GetTimingDiagnostics() noexcept override
	{
		return m_timingDiagnostics != nullptr && m_timingDiagnostics->SupportsTimestampQueries() ? m_timingDiagnostics.get() : nullptr;
	}

	const RenderTimingDiagnostics* GetTimingDiagnostics() const noexcept override
	{
		return m_timingDiagnostics != nullptr && m_timingDiagnostics->SupportsTimestampQueries() ? m_timingDiagnostics.get() : nullptr;
	}

	RenderMessageDiagnostics* GetMessageDiagnostics() noexcept override
	{
		return m_messageDiagnostics != nullptr && m_messageDiagnostics->SupportsDebugMessages() ? m_messageDiagnostics.get() : nullptr;
	}

	const RenderMessageDiagnostics* GetMessageDiagnostics() const noexcept override
	{
		return m_messageDiagnostics != nullptr && m_messageDiagnostics->SupportsDebugMessages() ? m_messageDiagnostics.get() : nullptr;
	}

	RenderMemoryDiagnostics* GetMemoryDiagnostics() noexcept override { return m_memoryDiagnostics.get(); }

	const RenderMemoryDiagnostics* GetMemoryDiagnostics() const noexcept override { return m_memoryDiagnostics.get(); }

private:
	std::unique_ptr<RenderObjectDiagnostics> m_objectDiagnostics;
	std::unique_ptr<RenderTimingDiagnostics> m_timingDiagnostics;
	std::unique_ptr<RenderMessageDiagnostics> m_messageDiagnostics;
	std::unique_ptr<RenderMemoryDiagnostics> m_memoryDiagnostics;
};

std::unique_ptr<RenderDiagnostics> CreateRhiDiagnosticsComposition(
    std::unique_ptr<RenderObjectDiagnostics> objectDiagnostics,
    std::unique_ptr<RenderTimingDiagnostics> timingDiagnostics,
    std::unique_ptr<RenderMessageDiagnostics> messageDiagnostics,
    std::unique_ptr<RenderMemoryDiagnostics> memoryDiagnostics)
{
	return std::make_unique<RhiDiagnosticsComposition>(std::move(objectDiagnostics), std::move(timingDiagnostics), std::move(messageDiagnostics), std::move(memoryDiagnostics));
}
