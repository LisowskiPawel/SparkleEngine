#include "PCH.h"
#include "D3D12/Diagnostics/D3D12Verify.h"
#include "Platform/Public/Window/Win32WindowInterop.h"
#include "D3D12/Presentation/D3D12SwapChain.h"
#include "RHI/Public/Device/RhiCVars.h"
#include "Platform/Public/Window/Window.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/D3D12TypeConversions.h"
#include "D3D12/Descriptors/D3D12DescriptorHeaps.h"
#include "RHI/Public/Presentation/RhiPresentationDefaults.h"

#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_d3d12SwapChainLogger, "RHI.D3D12.SwapChain");

D3D12SwapChain::D3D12SwapChain(D3D12Device& device, Window& window, D3D12DescriptorHeaps& descriptorHeapManager, const RhiPresentationConfiguration& presentationConfiguration) :
	m_device(device),
	m_backBufferCount(presentationConfiguration.BackBufferCount),
	m_maximumFramesInFlight(presentationConfiguration.MaximumFramesInFlight),
	m_window(&window),
	m_descriptorHeaps(&descriptorHeapManager)
{
	m_buffers.resize(m_backBufferCount);
	m_rtvHandles.resize(m_backBufferCount);
	AllocateHandles();
	Create();

	CHECK_D3D12(GetPresentationInterface()->SetMaximumFrameLatency(m_maximumFramesInFlight));
	m_waitableObject = GetPresentationInterface()->GetFrameLatencyWaitableObject();
	if (m_waitableObject == nullptr)
	{
		Diagnostics::Fatal(g_d3d12SwapChainLogger, __FILE__, __LINE__, "D3D12 swap chain did not expose its frame-latency waitable object.");
	}

	UpdateCurrentBackBufferIndex();

	CreateRenderTargetViews();
}

D3D12SwapChain::~D3D12SwapChain() noexcept
{
	ReleaseBuffers();
	ReleaseRenderTargetHandles();
	if (m_waitableObject != nullptr)
	{
		CloseHandle(m_waitableObject);
		m_waitableObject = nullptr;
	}
	m_externalSwapChain.Reset();
	m_swapChain.Reset();
}

UINT D3D12SwapChain::GetWindowWidth() const noexcept
{
	return m_window->GetWidth();
}

UINT D3D12SwapChain::GetWindowHeight() const noexcept
{
	return m_window->GetHeight();
}

bool D3D12SwapChain::HasValidWindowSize() const noexcept
{
	return m_window->HasValidSize();
}

void D3D12SwapChain::Create()
{
	DXGI_SWAP_CHAIN_DESC1 swapChainDesc{};
	swapChainDesc.Width = GetWindowWidth();
	swapChainDesc.Height = GetWindowHeight();
	swapChainDesc.Format = D3D12TypeConversions::ToDxgiFormat(RhiPresentationDefaults::SdrColorFormat);
	swapChainDesc.Stereo = false;
	swapChainDesc.SampleDesc.Quality = 0;
	swapChainDesc.SampleDesc.Count = 1;
	swapChainDesc.BufferUsage = DXGI_USAGE_BACK_BUFFER | DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc.BufferCount = m_backBufferCount;
	swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
	swapChainDesc.Flags = ComputeSwapChainFlags();

	DXGI_SWAP_CHAIN_FULLSCREEN_DESC swapChainFullsceenDesc{};
	swapChainFullsceenDesc.Windowed = true;

	ComPtr<IDXGIFactory7> externalFactory;
	const auto& presentationFactory = m_device.GetDxgiFactory();

	const bool bFactoryUpgraded = m_device.TryUpgradeInterposerInterface(
		RhiInterposerInterfaceKind::PresentationFactory,
		presentationFactory.Get(),
		IID_PPV_ARGS(externalFactory.ReleaseAndGetAddressOf()));

	if (bFactoryUpgraded)
	{
		ComPtr<IDXGISwapChain1> externalSwapChain;

		const HRESULT createResult = externalFactory->CreateSwapChainForHwnd(
			m_device.GetPresentationCommandQueue(),
			static_cast<HWND>(GetWin32WindowHandle(*m_window)),
			&swapChainDesc,
			&swapChainFullsceenDesc,
			nullptr,
			externalSwapChain.ReleaseAndGetAddressOf());

		const bool bSwapChainCreated = SUCCEEDED(createResult);
		const bool bSwapChainUpgraded = bSwapChainCreated && SUCCEEDED(externalSwapChain.As(&m_externalSwapChain));

		const bool bNativeSwapChainResolved = bSwapChainUpgraded
			&& m_device.TryResolveNativeInterface(RhiInterposerInterfaceKind::PresentationSurface, m_externalSwapChain.Get(), IID_PPV_ARGS(m_swapChain.ReleaseAndGetAddressOf()));

		if (bNativeSwapChainResolved)
		{
			m_device.NotifyInterposerPresentationReady(true);
			return;
		}

		m_externalSwapChain.Reset();
	}

	ComPtr<IDXGISwapChain1> swapChain;
	CHECK_D3D12(m_device.GetDxgiFactory()->CreateSwapChainForHwnd(
		m_device.GetCommandQueue().Get(),
		static_cast<HWND>(GetWin32WindowHandle(*m_window)),
		&swapChainDesc,
		&swapChainFullsceenDesc,
		nullptr,
		swapChain.ReleaseAndGetAddressOf()));
	CHECK_D3D12(swapChain.As(&m_swapChain));
	m_device.NotifyInterposerPresentationReady(false);
}

void D3D12SwapChain::Resize()
{
	if (!HasValidWindowSize())
	{
		return;
	}

	ReleaseBuffers();
	ResizeBuffersToWindow();
	CreateRenderTargetViews();

	UpdateCurrentBackBufferIndex();
}

void D3D12SwapChain::ResizeBuffersToWindow()
{
	auto* const swapChain = GetPresentationInterface();
	const UINT width = GetWindowWidth();
	const UINT height = GetWindowHeight();
	const DXGI_FORMAT format = D3D12TypeConversions::ToDxgiFormat(RhiPresentationDefaults::SdrColorFormat);
	const UINT flags = ComputeSwapChainFlags();
	CHECK_D3D12(swapChain->ResizeBuffers(m_backBufferCount, width, height, format, flags));
}

void D3D12SwapChain::AllocateHandles()
{
	for (UINT i = 0; i < m_backBufferCount; i++)
	{
		m_rtvHandles[i] = m_descriptorHeaps->GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE_RTV).Allocate();
	}
}

void D3D12SwapChain::CreateRenderTargetViews()
{
	for (UINT i = 0; i < m_backBufferCount; i++)
	{
		CHECK_D3D12(GetPresentationInterface()->GetBuffer(i, IID_PPV_ARGS(m_buffers[i].ReleaseAndGetAddressOf())));
		m_buffers[i]->SetName(L"RHI_BackBuffer");

		D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{};
		rtvDesc.Format = D3D12TypeConversions::ToDxgiFormat(RhiPresentationDefaults::SdrColorFormat);
		rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
		rtvDesc.Texture2D.MipSlice = 0;
		rtvDesc.Texture2D.PlaneSlice = 0;

		m_device.GetNativeDevice()->CreateRenderTargetView(m_buffers[i].Get(), &rtvDesc, GetCPUHandle(i));
	}
}

UINT D3D12SwapChain::GetAllowTearingFlag() const
{
	BOOL allowTearing = FALSE;

	m_device.GetDxgiFactory()->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allowTearing, sizeof(allowTearing));

	return (allowTearing == TRUE) ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0u;
}

UINT D3D12SwapChain::GetFrameLatencyWaitableFlag() const
{
	return DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
}

UINT D3D12SwapChain::ComputeSwapChainFlags() const
{
	UINT flags = 0u;
	flags |= GetFrameLatencyWaitableFlag();
	flags |= GetAllowTearingFlag();
	return flags;
}

RhiViewport D3D12SwapChain::GetDefaultViewport() const
{
	const D3D12_RESOURCE_DESC backBuffer = GetCurrentResource()->GetDesc();
	return RhiViewport{.X = 0.0f, .Y = 0.0f, .Width = static_cast<float>(backBuffer.Width), .Height = static_cast<float>(backBuffer.Height), .MinDepth = 0.0f, .MaxDepth = 1.0f};
}

void D3D12SwapChain::Present()
{
	const bool bVSync = CVarVSync.Get();
	UINT presentInterval = bVSync ? 1u : 0u;
	UINT presentFlags = 0u;
	if (!bVSync)
	{
		BOOL allowTearing = FALSE;
		m_device.GetDxgiFactory()->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allowTearing, sizeof(allowTearing));
		presentFlags = (allowTearing == TRUE) ? DXGI_PRESENT_ALLOW_TEARING : 0u;
	}

	const HRESULT result = GetPresentationInterface()->Present(presentInterval, presentFlags);
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	m_device.ObserveGpuCrash(result);
	#endif
	CHECK_D3D12(result);
}

void D3D12SwapChain::WaitForPresentationSlot() const noexcept
{
	const DWORD waitResult = WaitForSingleObject(m_waitableObject, INFINITE);
	if (waitResult != WAIT_OBJECT_0)
	{
		const auto failureMessage = std::format("D3D12 frame-latency wait failed with result 0x{:08X}.", waitResult);
		Diagnostics::Fatal(g_d3d12SwapChainLogger, __FILE__, __LINE__, failureMessage);
	}
}

IDXGISwapChain3* D3D12SwapChain::GetPresentationInterface() const noexcept
{
	return m_externalSwapChain != nullptr ? m_externalSwapChain.Get() : m_swapChain.Get();
}

void D3D12SwapChain::ReleaseBuffers()
{
	for (UINT i = 0; i < m_backBufferCount; i++)
	{
		m_buffers[i].Reset();
	}
}

void D3D12SwapChain::ReleaseRenderTargetHandles() noexcept
{
	for (UINT i = 0; i < m_backBufferCount; i++)
	{
		if (m_rtvHandles[i].IsValid())
		{
			m_descriptorHeaps->GetHeap(D3D12_DESCRIPTOR_HEAP_TYPE_RTV).Free(m_rtvHandles[i]);
		}
	}
}
