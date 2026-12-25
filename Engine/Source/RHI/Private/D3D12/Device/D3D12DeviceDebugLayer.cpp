#include "PCH.h"

#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Diagnostics/D3D12DebugLayer.h"
#include "Diagnostics/RhiDiagnosticMessage.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
#include "D3D12/Diagnostics/GpuCrash/D3D12GpuCrash.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"
#endif

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12GpuCrashLogger, "RHI.D3D12.GpuCrash");
#endif

void D3D12Device::InitializeDebugLayer() noexcept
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
		m_debugMessenger = std::make_unique<D3D12DebugLayer>(bEnableValidation, bRequireDred);
		#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
		if (bRequireDred && !m_debugMessenger->SupportsCrashDiagnostics())
		{
			Diagnostics::Fatal(g_d3d12GpuCrashLogger, __FILE__, __LINE__, "Requested GPU crash diagnostics require pre-device DRED configuration.");
		}
		#endif
	}
	#endif
	#if ENGINE_GPU_VALIDATION
	// The render owner creates and destroys the RHI on the thread that tracks DXGI leaks.
	m_debugMessenger->InitDXGIDebug();
	#endif
}

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
void D3D12Device::ObserveGpuCrash(HRESULT result) noexcept
{
	D3D12GpuCrash::ObserveLoss(m_device.Get(), result, m_debugMessenger.get());
}
#endif

void D3D12Device::InitializeDeviceDiagnostics() noexcept
{
	#if ENGINE_GPU_VALIDATION
	m_debugMessenger->InitializeInfoQueue(*m_device.Get());
	#endif
}

bool D3D12Device::TryPopDebugMessage(RhiDiagnosticMessage& outMessage) noexcept
{
	#if ENGINE_GPU_VALIDATION
	return m_debugMessenger != nullptr && m_debugMessenger->TryPopMessage(outMessage);
	#else
	return false;
	#endif
}

bool D3D12Device::SupportsCrashDiagnostics() const noexcept
{
	#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING
	return m_debugMessenger != nullptr && m_debugMessenger->SupportsCrashDiagnostics();
	#else
	return false;
	#endif
}

void D3D12Device::CollectCrashDiagnostics() noexcept
{
	#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING
	if (m_debugMessenger != nullptr)
	{
		m_debugMessenger->CollectCrashDiagnostics(m_device.Get());
	}
	#endif
}
