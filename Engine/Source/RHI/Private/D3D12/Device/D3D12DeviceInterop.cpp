// Exchanges D3D12 and DXGI interfaces with the interposer that wraps them.

#include "D3D12/Device/D3D12Device.h"

ComPtr<ID3D12CommandQueue> D3D12Device::CreateInterposerGraphicsQueue() noexcept
{
	if (!m_bInterposerActive)
	{
		return {};
	}

	const D3D12_COMMAND_QUEUE_DESC queueDesc{.Type = D3D12_COMMAND_LIST_TYPE_DIRECT};
	ComPtr<ID3D12Device10> externalDevice;
	ComPtr<ID3D12CommandQueue> externalQueue;
	ComPtr<ID3D12CommandQueue> nativeQueue;
	const auto deviceHandle = m_device.Get();
	const bool bUpgraded = TryUpgradeInterposerInterface(RhiInterposerInterfaceKind::GraphicsDevice, deviceHandle, IID_PPV_ARGS(&externalDevice));
	bool bResolved = false;
	if (bUpgraded)
	{
		const HRESULT result = externalDevice->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&externalQueue));
		if (SUCCEEDED(result))
		{
			auto* const queue = externalQueue.Get();
			bResolved = TryResolveNativeInterface(RhiInterposerInterfaceKind::GraphicsQueue, queue, IID_PPV_ARGS(&nativeQueue));
		}
	}
	if (!bResolved)
	{
		DisableInterposer();
		return {};
	}

	m_externalDevice = std::move(externalDevice);
	m_externalCommandQueue = std::move(externalQueue);
	return nativeQueue;
}

bool D3D12Device::TryUpgradeInterposerInterface(RhiInterposerInterfaceKind kind, IUnknown* nativeInterface, REFIID requestedInterface, void** upgradedInterface) noexcept
{
	const bool bUpgradeUnavailable = !m_bInterposerActive || m_interposerHooks.UpgradeInterface == nullptr;
	const bool bMissingInterface = nativeInterface == nullptr || upgradedInterface == nullptr;
	if (bUpgradeUnavailable || bMissingInterface)
	{
		return false;
	}

	*upgradedInterface = nullptr;
	void* candidate = nativeInterface;
	if (!m_interposerHooks.UpgradeInterface(kind, &candidate, m_interposerHooks.UserData) || candidate == nullptr)
	{
		return false;
	}

	IUnknown* candidateInterface = static_cast<IUnknown*>(candidate);
	const HRESULT result = candidateInterface->QueryInterface(requestedInterface, upgradedInterface);
	if (candidateInterface != nativeInterface)
	{
		// Interface upgrades transfer the initial proxy reference. QueryInterface
		// above produced the reference retained by the RHI.
		candidateInterface->Release();
	}
	return SUCCEEDED(result) && *upgradedInterface != nullptr;
}

bool D3D12Device::TryResolveNativeInterface(RhiInterposerInterfaceKind kind, IUnknown* externalInterface, REFIID requestedInterface, void** nativeInterface) noexcept
{
	const bool bCannotResolve = m_interposerHooks.ResolveNativeInterface == nullptr || externalInterface == nullptr;
	if (bCannotResolve || nativeInterface == nullptr)
	{
		return false;
	}

	*nativeInterface = nullptr;
	void* resolved = nullptr;
	const bool bInterfaceResolved = m_interposerHooks.ResolveNativeInterface(kind, externalInterface, &resolved, m_interposerHooks.UserData);
	const bool bInterfaceAvailable = bInterfaceResolved && resolved != nullptr;

	if (!bInterfaceAvailable)
	{
		return false;
	}

	IUnknown* resolvedInterface = static_cast<IUnknown*>(resolved);
	const HRESULT result = resolvedInterface->QueryInterface(requestedInterface, nativeInterface);
	// Native-interface resolution transfers one reference regardless of whether
	// the returned pointer aliases the input.
	resolvedInterface->Release();
	return SUCCEEDED(result) && *nativeInterface != nullptr;
}
