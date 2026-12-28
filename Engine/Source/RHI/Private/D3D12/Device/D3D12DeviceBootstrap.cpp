// Creates the D3D12 debug layer, DXGI factory, adapter and device, and reports what the debug layer knows of a crash.

#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Device/D3D12Capabilities.h"
#include "D3D12/Diagnostics/D3D12DebugLayer.h"
#include "D3D12/Diagnostics/D3D12Result.h"
#include "Device/RhiDeviceSettings.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "D3D12/Diagnostics/GpuCrash/D3D12GpuCrash.h"
  #include "Diagnostics/GpuCrash/GpuCrashSession.h"
#endif

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12RhiLogger, "RHI.D3D12");

static constexpr D3D_FEATURE_LEVEL RequiredFeatureLevel = D3D_FEATURE_LEVEL_12_1;

void D3D12Device::InitializeDebugLayer() noexcept
{
#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING
	constexpr bool bEnableValidation = ENGINE_GPU_VALIDATION != 0;

  #if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	const bool bRequireDred = GpuCrashSession::Current() != nullptr;
  #else
	constexpr bool bRequireDred = false;
  #endif

	const bool bNeedDebugLayer = bEnableValidation || bRequireDred;
	if (bNeedDebugLayer)
	{
		m_debugLayer = std::make_unique<D3D12DebugLayer>(bEnableValidation, bRequireDred);
		const bool bMissingDred = bRequireDred && !m_debugLayer->SupportsCrashDiagnostics();
		if (bMissingDred)
		{
			Diagnostics::Fatal(g_d3d12RhiLogger, __FILE__, __LINE__, "Requested GPU crash diagnostics require pre-device DRED configuration.");
		}
	}
#endif
#if ENGINE_GPU_VALIDATION
	// The render owner creates and destroys the RHI on the thread that tracks DXGI leaks.
	m_debugLayer->InitDXGIDebug();
#endif
}

void D3D12Device::CreateFactory()
{
#if ENGINE_GPU_VALIDATION
	UINT dxgiFactoryFlags = DXGI_CREATE_FACTORY_DEBUG;
#else
	UINT dxgiFactoryFlags = 0;
#endif

	ComPtr<IDXGIFactory7> createdFactory;
	const HRESULT factoryResult = CreateDXGIFactory2(dxgiFactoryFlags, IID_PPV_ARGS(createdFactory.ReleaseAndGetAddressOf()));
	D3D12Result::RequireSuccess(factoryResult, "CreateDXGIFactory2", g_d3d12RhiLogger);
	const auto createdFactoryHandle = createdFactory.Get();
	const bool bResolvedFactory = TryResolveNativeInterface(RhiInterposerInterfaceKind::PresentationFactory, createdFactoryHandle, IID_PPV_ARGS(&m_dxgiFactory));
	if (!bResolvedFactory)
	{
		m_dxgiFactory = std::move(createdFactory);
	}
}

static bool SupportsRequiredDevice(IDXGIAdapter1& adapter) noexcept
{
	DXGI_ADAPTER_DESC1 desc{};
	const auto result = adapter.GetDesc1(&desc);
	const bool bSkipAdapter = FAILED(result) || (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0;
	if (bSkipAdapter)
	{
		return false;
	}

	const auto deviceCreationResult = D3D12CreateDevice(&adapter, RequiredFeatureLevel, _uuidof(ID3D12Device), nullptr);
	const bool bRequiredDevice = SUCCEEDED(deviceCreationResult);
	return bRequiredDevice;
}

void D3D12Device::SelectAdapter() noexcept
{
	const DXGI_GPU_PREFERENCE preference = CVarPreferHighPerformanceAdapter.Get() ? DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE : DXGI_GPU_PREFERENCE_MINIMUM_POWER;

	// The preference only orders the adapters, so this visits every adapter of the system.
	for (UINT adapterIndex = 0;; ++adapterIndex)
	{
		ComPtr<IDXGIAdapter1> candidate;
		const HRESULT enumerationResult = m_dxgiFactory->EnumAdapterByGpuPreference(adapterIndex, preference, IID_PPV_ARGS(candidate.ReleaseAndGetAddressOf()));
		const bool bEnumerationResultDiffers = enumerationResult != S_OK;
		if (bEnumerationResultDiffers)
		{
			Diagnostics::Fatal(g_d3d12RhiLogger, __FILE__, __LINE__, "No hardware adapter supports the D3D12 feature level the engine requires.");
		}

		const bool bSupportsRequiredDevice = static_cast<bool>(SupportsRequiredDevice(*candidate.Get()));
		if (bSupportsRequiredDevice)
		{
			m_adapter = candidate;
			return;
		}
	}
}

void D3D12Device::CreateDevice()
{
	SelectAdapter();

	ComPtr<ID3D12Device10> createdDevice;
	const auto adapterHandle = m_adapter.Get();
	const HRESULT deviceResult = D3D12CreateDevice(adapterHandle, RequiredFeatureLevel, IID_PPV_ARGS(createdDevice.ReleaseAndGetAddressOf()));
	D3D12Result::RequireSuccess(deviceResult, "D3D12CreateDevice", g_d3d12RhiLogger);
	const auto createdDeviceHandle = createdDevice.Get();
	const bool bResolvedDevice = TryResolveNativeInterface(RhiInterposerInterfaceKind::GraphicsDevice, createdDeviceHandle, IID_PPV_ARGS(&m_device));
	if (!bResolvedDevice)
	{
		m_device = std::move(createdDevice);
	}

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	D3D12GpuCrash::Initialize(m_device.Get());
#endif

	const RhiAdapterIdentity adapterIdentity = BuildD3D12AdapterIdentity(*this);
	StartInterposer(NativeGraphicsDeviceHandle{m_device.Get()}, adapterIdentity);
	BuildRayTracingCapabilities();

#if ENGINE_GPU_VALIDATION
	m_debugLayer->StartMessageLog(*m_device.Get());
#endif
}

void D3D12Device::RequireShaderModel66() const noexcept
{
	D3D12_FEATURE_DATA_SHADER_MODEL shaderModel = {};
	shaderModel.HighestShaderModel = D3D_SHADER_MODEL_6_6;
	const HRESULT supportResult = m_device->CheckFeatureSupport(D3D12_FEATURE_SHADER_MODEL, &shaderModel, sizeof(shaderModel));
	const bool bUnsupportedShaderModel = FAILED(supportResult) || shaderModel.HighestShaderModel < D3D_SHADER_MODEL_6_6;
	if (bUnsupportedShaderModel)
	{
		Diagnostics::Fatal(g_d3d12RhiLogger, __FILE__, __LINE__, "Device does not support the engine minimum Shader Model 6.6.");
	}
}

void D3D12Device::LogCrashDiagnostics() noexcept
{
#if ENGINE_GPU_VALIDATION || SPARKLE_WITH_GPU_CRASH_DEBUGGING
	const bool bHasDebugLayer = m_debugLayer != nullptr;
	if (bHasDebugLayer)
	{
		for (const std::string& line : m_debugLayer->CollectCrashDiagnostics(*m_device.Get()))
		{
			SPDLOG_LOGGER_ERROR(g_d3d12RhiLogger, "{}", line);
		}
	}
#endif
}

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
void D3D12Device::ObserveGpuCrash(HRESULT result) noexcept
{
	const auto deviceHandle = m_device.Get();
	const auto debugLayerPointer = m_debugLayer.get();
	D3D12GpuCrash::ObserveLoss(deviceHandle, result, debugLayerPointer);
}
#endif
