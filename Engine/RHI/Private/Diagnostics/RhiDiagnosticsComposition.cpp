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
		RenderMessageDiagnostics* messageDiagnostics,
		RenderMemoryDiagnostics& memoryDiagnostics) noexcept :
		m_objectDiagnostics(std::move(objectDiagnostics)),
		m_timingDiagnostics(std::move(timingDiagnostics)),
		m_messageDiagnostics(messageDiagnostics),
		m_memoryDiagnostics(memoryDiagnostics)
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
		return m_messageDiagnostics != nullptr && m_messageDiagnostics->SupportsDebugMessages() ? m_messageDiagnostics : nullptr;
	}

	const RenderMessageDiagnostics* GetMessageDiagnostics() const noexcept override
	{
		return m_messageDiagnostics != nullptr && m_messageDiagnostics->SupportsDebugMessages() ? m_messageDiagnostics : nullptr;
	}

	RenderMemoryDiagnostics* GetMemoryDiagnostics() noexcept override { return &m_memoryDiagnostics; }

	const RenderMemoryDiagnostics* GetMemoryDiagnostics() const noexcept override { return &m_memoryDiagnostics; }

private:
	std::unique_ptr<RenderObjectDiagnostics> m_objectDiagnostics;
	std::unique_ptr<RenderTimingDiagnostics> m_timingDiagnostics;
	RenderMessageDiagnostics* m_messageDiagnostics;
	RenderMemoryDiagnostics& m_memoryDiagnostics;
};

std::unique_ptr<RenderDiagnostics> CreateRhiDiagnosticsComposition(
	std::unique_ptr<RenderObjectDiagnostics> objectDiagnostics,
	std::unique_ptr<RenderTimingDiagnostics> timingDiagnostics,
	RenderMessageDiagnostics* messageDiagnostics,
	RenderMemoryDiagnostics& memoryDiagnostics)
{
	return std::make_unique<RhiDiagnosticsComposition>(std::move(objectDiagnostics), std::move(timingDiagnostics), messageDiagnostics, memoryDiagnostics);
}
