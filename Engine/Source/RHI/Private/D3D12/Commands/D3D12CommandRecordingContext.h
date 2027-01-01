// Creates the D3D12 command allocators and lists that the command recording context reuses.

#pragma once

#include "Commands/CommandRecordingContext.h"

class D3D12DescriptorAllocator;
class D3D12Device;

class D3D12CommandRecordingContext final : public CommandRecordingContext
{
public:
	D3D12CommandRecordingContext(D3D12Device& device, GpuMemoryAllocator& memoryAllocator, const D3D12DescriptorAllocator& descriptorAllocator, std::uint32_t maximumFramesInFlight) noexcept;
};
