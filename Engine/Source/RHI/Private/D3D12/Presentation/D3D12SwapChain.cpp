// The DXGI flip-model swap chain of one window, its render-target views and its frame-latency wait.

#include "D3D12/Presentation/D3D12SwapChain.h"

#include "D3D12/Commands/D3D12CommandQueue.h"
#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/Descriptors/D3D12DescriptorHeaps.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Diagnostics/D3D12Result.h"
#include "Platform/Public/Window/Win32WindowInterop.h"
#include "Platform/Public/Window/Window.h"
#include "Presentation/VSyncSettings.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"

#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12SwapChainLogger, "RHI.D3D12.SwapChain");

static bool QueryTearingSupport(IDXGIFactory7& factory) noexcept
{
	BOOL bAllowTearing = FALSE;
	const HRESULT result = factory.CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &bAllowTearing, sizeof(bAllowTearing));
	const bool bQueryTearingSupport = SUCCEEDED(result) && bAllowTearing == TRUE;
	return bQueryTearingSupport;
}

D3D12SwapChain::D3D12SwapChain(D3D12Device& device, Window& window, D3D12DescriptorHeaps& descriptorHeaps) :
	SwapChain(window, device.GetCommandQueue(RhiQueueType::Graphics)),
	m_device(device),
	m_descriptorHeaps(descriptorHeaps),
	m_bAllowsTearing(QueryTearingSupport(*device.GetDxgiFactory().Get())),
	m_backBuffers(m_backBufferCount)
{
	for (BackBuffer& backBuffer : m_backBuffers)
	{
		backBuffer.RenderTargetView = m_descriptorHeaps.GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE_RTV).Allocate();
	}

	Create();

	IDXGISwapChain3& swapChain = GetPresentationInterface();
	const auto result = swapChain.SetMaximumFrameLatency(m_maximumFramesInFlight);
	D3D12Result::RequireSuccess(result, "IDXGISwapChain2::SetMaximumFrameLatency", g_d3d12SwapChainLogger);
	m_waitableObject = swapChain.GetFrameLatencyWaitableObject();
	const bool bMissingWaitableObject = m_waitableObject == nullptr;
	if (bMissingWaitableObject)
	{
		Diagnostics::Fatal(g_d3d12SwapChainLogger, __FILE__, __LINE__, "D3D12 swap chain did not expose its frame-latency waitable object.");
	}

	LoadBackBuffers();
}

D3D12SwapChain::~D3D12SwapChain() noexcept
{
	for (BackBuffer& backBuffer : m_backBuffers)
	{
		backBuffer.Resource.Reset();
		m_descriptorHeaps.GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE_RTV).Free(backBuffer.RenderTargetView);
	}

	CloseHandle(m_waitableObject);

	// The interposer's wrapper goes before the swap chain it wraps.
	m_externalSwapChain.Reset();
}

UINT D3D12SwapChain::ComputeSwapChainFlags() const noexcept
{
	const auto swapChainFlags = DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT | (m_bAllowsTearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0u);
	return swapChainFlags;
}

// The window switches to a borderless full screen itself. DXGI would answer the same Alt+Enter with an exclusive one, in
// which a present that allows tearing fails.
static void LeaveFullscreenToWindow(IDXGISwapChain3& swapChain, HWND window)
{
	ComPtr<IDXGIFactory> factory;
	const auto result = swapChain.GetParent(IID_PPV_ARGS(&factory));
	D3D12Result::RequireSuccess(result, "IDXGISwapChain::GetParent", g_d3d12SwapChainLogger);
	const auto makeWindowAssociationResult = factory->MakeWindowAssociation(window, DXGI_MWA_NO_ALT_ENTER);
	D3D12Result::RequireSuccess(makeWindowAssociationResult, "IDXGIFactory::MakeWindowAssociation", g_d3d12SwapChainLogger);
}

void D3D12SwapChain::Create()
{
	const auto win32WindowHandle = GetWin32WindowHandle(m_window);
	const auto windowHandle = static_cast<HWND>(win32WindowHandle);
	const DXGI_SWAP_CHAIN_DESC1 desc{
		.Width = m_window.GetWidth(),
		.Height = m_window.GetHeight(),
		.Format = D3D12TypeConversions::ToDxgiFormat(kRhiSdrColorFormat),
		.SampleDesc = {.Count = 1},
		.BufferUsage = DXGI_USAGE_BACK_BUFFER | DXGI_USAGE_RENDER_TARGET_OUTPUT,
		.BufferCount = m_backBufferCount,
		.Scaling = DXGI_SCALING_STRETCH,
		.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD,
		.AlphaMode = DXGI_ALPHA_MODE_IGNORE,
		.Flags = ComputeSwapChainFlags()};

	const bool bInterposed = TryCreateInterposed(desc);
	if (!bInterposed)
	{
		ID3D12CommandQueue* const graphicsQueue = m_device.GetCommandQueue(RhiQueueType::Graphics).GetNativeQueue().Get();
		ComPtr<IDXGISwapChain1> swapChain;
		const HRESULT createResult = m_device.GetDxgiFactory()->CreateSwapChainForHwnd(graphicsQueue, windowHandle, &desc, nullptr, nullptr, &swapChain);
		D3D12Result::RequireSuccess(createResult, "IDXGIFactory2::CreateSwapChainForHwnd", g_d3d12SwapChainLogger);
		const auto result = swapChain.As(&m_swapChain);
		D3D12Result::RequireSuccess(result, "IDXGISwapChain1::QueryInterface", g_d3d12SwapChainLogger);
	}

	LeaveFullscreenToWindow(*m_swapChain.Get(), windowHandle);
	m_device.NotifyInterposerPresentationReady(bInterposed);
}

bool D3D12SwapChain::TryCreateInterposed(const DXGI_SWAP_CHAIN_DESC1& desc)
{
	ComPtr<IDXGIFactory7> externalFactory;
	IDXGIFactory7* const nativeFactory = m_device.GetDxgiFactory().Get();
	const bool bUpgradedFactory = m_device.TryUpgradeInterposerInterface(RhiInterposerInterfaceKind::PresentationFactory, nativeFactory, IID_PPV_ARGS(&externalFactory));
	if (!bUpgradedFactory)
	{
		return false;
	}

	const auto win32WindowHandle = GetWin32WindowHandle(m_window);
	const auto windowHandle = static_cast<HWND>(win32WindowHandle);
	ComPtr<IDXGISwapChain1> externalSwapChain;
	auto* const presentationCommandQueue = m_device.GetPresentationCommandQueue();
	const HRESULT createResult = externalFactory->CreateSwapChainForHwnd(presentationCommandQueue, windowHandle, &desc, nullptr, nullptr, &externalSwapChain);
	const bool bUpgraded = SUCCEEDED(createResult) && SUCCEEDED(externalSwapChain.As(&m_externalSwapChain));
	const bool bResolved = bUpgraded
		&& m_device.TryResolveNativeInterface(RhiInterposerInterfaceKind::PresentationSurface, m_externalSwapChain.Get(), IID_PPV_ARGS(m_swapChain.ReleaseAndGetAddressOf()));
	if (!bResolved)
	{
		m_externalSwapChain.Reset();
	}

	return bResolved;
}

void D3D12SwapChain::ResizeNative() noexcept
{
	for (BackBuffer& backBuffer : m_backBuffers)
	{
		backBuffer.Resource.Reset();
	}

	const DXGI_FORMAT format = D3D12TypeConversions::ToDxgiFormat(kRhiSdrColorFormat);
	const auto width = m_window.GetWidth();
	const auto height = m_window.GetHeight();
	const auto swapChainFlags = ComputeSwapChainFlags();
	const HRESULT result = GetPresentationInterface().ResizeBuffers(m_backBufferCount, width, height, format, swapChainFlags);
	D3D12Result::RequireSuccess(result, "IDXGISwapChain::ResizeBuffers", g_d3d12SwapChainLogger);
	LoadBackBuffers();
}

void D3D12SwapChain::LoadBackBuffers()
{
	IDXGISwapChain3& swapChain = GetPresentationInterface();
	const D3D12_RENDER_TARGET_VIEW_DESC viewDesc{.Format = D3D12TypeConversions::ToDxgiFormat(kRhiSdrColorFormat), .ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D};
	for (UINT index = 0; index < m_backBufferCount; ++index)
	{
		BackBuffer& backBuffer = m_backBuffers[index];
		const auto result = swapChain.GetBuffer(index, IID_PPV_ARGS(&backBuffer.Resource));
		D3D12Result::RequireSuccess(result, "IDXGISwapChain::GetBuffer", g_d3d12SwapChainLogger);
		backBuffer.Resource->SetName(L"RHI_BackBuffer");
		const auto cpu = backBuffer.RenderTargetView.GetCPU();
		const auto resourceHandle = backBuffer.Resource.Get();
		m_device.GetNativeDevice()->CreateRenderTargetView(resourceHandle, &viewDesc, cpu);
	}

	m_currentBackBufferIndex = swapChain.GetCurrentBackBufferIndex();
}

void D3D12SwapChain::WaitForPresentationSlot() noexcept
{
	const DWORD waitResult = WaitForSingleObject(m_waitableObject, INFINITE);
	const bool bWaitResultDiffers = waitResult != WAIT_OBJECT_0;
	if (bWaitResultDiffers)
	{
		const auto failureMessage = std::format("D3D12 frame-latency wait failed with result 0x{:08X}.", waitResult);
		Diagnostics::Fatal(g_d3d12SwapChainLogger, __FILE__, __LINE__, failureMessage);
	}
}

// DXGI hands out the back buffers in a fixed order and in the present state.
bool D3D12SwapChain::AcquireBackBuffer(RhiCommandList&, std::uint32_t) noexcept
{
	m_currentBackBufferIndex = GetPresentationInterface().GetCurrentBackBufferIndex();
	return true;
}

void D3D12SwapChain::Present() noexcept
{
	const bool bVSync = CVarVSync.Get();
	const UINT presentFlags = !bVSync && m_bAllowsTearing ? DXGI_PRESENT_ALLOW_TEARING : 0u;
	const HRESULT result = GetPresentationInterface().Present(bVSync ? 1u : 0u, presentFlags);

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	m_device.ObserveGpuCrash(result);
#endif

	D3D12Result::RequireSuccess(result, "IDXGISwapChain::Present", g_d3d12SwapChainLogger);
}

RhiResourceHandle D3D12SwapChain::GetBackBuffer() const noexcept
{
	auto backBuffer = RhiResourceHandle{m_backBuffers[m_currentBackBufferIndex].Resource.Get()};
	return backBuffer;
}

RhiCpuDescriptorHandle D3D12SwapChain::GetBackBufferView() const noexcept
{
	auto backBufferView = RhiCpuDescriptorHandle{m_backBuffers[m_currentBackBufferIndex].RenderTargetView.GetCPU().ptr};
	return backBufferView;
}

RhiViewport D3D12SwapChain::GetViewport() const noexcept
{
	const D3D12_RESOURCE_DESC desc = m_backBuffers[m_currentBackBufferIndex].Resource->GetDesc();
	RhiViewport viewport = {.Width = static_cast<float>(desc.Width), .Height = static_cast<float>(desc.Height), .MaxDepth = 1.0f};
	return viewport;
}

IDXGISwapChain3& D3D12SwapChain::GetPresentationInterface() const noexcept
{
	auto& presentationInterface = m_externalSwapChain != nullptr ? *m_externalSwapChain.Get() : *m_swapChain.Get();
	return presentationInterface;
}
