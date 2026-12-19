#include "PCH.h"

#include "D3D12/Device/D3D12Rhi.h"
#include "D3D12/Diagnostics/D3D12DebugLayer.h"
#include "RHI/Public/Diagnostics/RhiDiagnostics.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "D3D12/Diagnostics/GpuCrash/D3D12GpuCrash.h"
  #include "Diagnostics/GpuCrash/GpuCrashSession.h"
#endif

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12GpuCrashLogger, "RHI.D3D12.GpuCrash");
#endif

void D3D12Rhi::InitializeDebugLayer() noexcept
{
#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING
	constexpr bool bEnableValidation = ENGINE_GPU_VALIDATION != 0;
  #if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	const bool bRequireDred = GpuCrashSession::Current() != nullptr;
  #else
	constexpr bool bRequireDred = false;
  #endif
	if (bEnableValidation || bRequireDred)
	{
		m_debugLayer = std::make_unique<D3D12DebugLayer>(bEnableValidation, bRequireDred);
  #if SPARKLE_WITH_GPU_CRASH_DEBUGGING
		if (bRequireDred && !m_debugLayer->SupportsCrashDiagnostics())
		{
			Diagnostics::Fatal(g_d3d12GpuCrashLogger, __FILE__, __LINE__, "Requested GPU crash diagnostics require pre-device DRED configuration.");
		}
  #endif
	}
#endif
#if ENGINE_GPU_VALIDATION
	// The render owner creates and destroys the RHI on the thread that tracks DXGI leaks.
	m_debugLayer->InitDXGIDebug();
#endif
}

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
void D3D12Rhi::ObserveGpuCrash(HRESULT result) noexcept
{
	D3D12GpuCrash::ObserveLoss(m_device.Get(), result, m_debugLayer.get());
}
#endif

void D3D12Rhi::InitializeDeviceDiagnostics() noexcept
{
#if ENGINE_GPU_VALIDATION
	m_debugLayer->InitializeInfoQueue(*m_device.Get());
#endif
}

bool D3D12Rhi::IsValidationEnabled() const noexcept
{
	// Validation builds require the debug layer to be enabled before creating the device.
	return ENGINE_GPU_VALIDATION != 0;
}

bool D3D12Rhi::SupportsDebugMessages() const noexcept
{
#if ENGINE_GPU_VALIDATION
	return m_debugLayer != nullptr && m_debugLayer->SupportsDebugMessages();
#else
	return false;
#endif
}

bool D3D12Rhi::TryPopDebugMessage(RhiDiagnosticMessage& outMessage) noexcept
{
#if ENGINE_GPU_VALIDATION
	return m_debugLayer != nullptr && m_debugLayer->TryPopMessage(outMessage);
#else
	static_cast<void>(outMessage);
	return false;
#endif
}

void D3D12Rhi::ClearDebugMessages() noexcept
{
#if ENGINE_GPU_VALIDATION
	if (m_debugLayer != nullptr)
	{
		m_debugLayer->ClearMessages();
	}
#endif
}

bool D3D12Rhi::SupportsCrashDiagnostics() const noexcept
{
#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING
	return m_debugLayer != nullptr && m_debugLayer->SupportsCrashDiagnostics();
#else
	return false;
#endif
}

void D3D12Rhi::CollectCrashDiagnostics() noexcept
{
#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING
	if (m_debugLayer != nullptr)
	{
		m_debugLayer->CollectCrashDiagnostics(m_device.Get());
	}
#endif
}
