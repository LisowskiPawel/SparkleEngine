// Reports what the D3D12 device supports in neutral terms.

#pragma once

#include "RHI/Public/Core/RhiCapabilities.h"

class D3D12Device;

RhiAdapterIdentity BuildD3D12AdapterIdentity(const D3D12Device& device) noexcept;
RhiCapabilities BuildD3D12Capabilities(D3D12Device& device, std::uint32_t maximumFramesInFlight) noexcept;
