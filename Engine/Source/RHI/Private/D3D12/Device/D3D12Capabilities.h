#pragma once

#include "RHI/Public/Core/RhiCapabilities.h"

class D3D12Device;
class D3D12SwapChain;

RhiAdapterIdentity BuildD3D12AdapterIdentity(const D3D12Device& device) noexcept;
RhiCapabilities BuildD3D12Capabilities(D3D12Device& device, D3D12SwapChain& swapChain) noexcept;
