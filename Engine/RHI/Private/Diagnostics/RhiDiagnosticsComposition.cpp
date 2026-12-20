#include "Diagnostics/RhiDiagnosticsComposition.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
#include "Diagnostics/GpuCrash/GpuCrashSession.h"
#endif

#include <utility>

class RhiDiagnosticsComposition final : public RenderDiagnostics
{
public:
	RhiDiagnosticsComposition(std::unique_ptr<RenderObjectDiagnostics> objectDiagnostics, RenderMessageDiagnostics* messageDiagnostics, RenderMemoryDiagnostics& memoryDiagnostics) noexcept :
	    m_objectDiagnostics(std::move(objectDiagnostics)),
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
	RenderMessageDiagnostics* m_messageDiagnostics;
	RenderMemoryDiagnostics& m_memoryDiagnostics;
};

std::unique_ptr<RenderDiagnostics> CreateRhiDiagnosticsComposition(
    std::unique_ptr<RenderObjectDiagnostics> objectDiagnostics,
    RenderMessageDiagnostics* messageDiagnostics,
    RenderMemoryDiagnostics& memoryDiagnostics)
{
	return std::make_unique<RhiDiagnosticsComposition>(std::move(objectDiagnostics), messageDiagnostics, memoryDiagnostics);
}
