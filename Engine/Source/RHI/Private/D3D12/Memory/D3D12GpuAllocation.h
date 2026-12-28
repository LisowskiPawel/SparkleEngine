// The D3D12 objects behind one buffer or texture.

#pragma once

#include "Memory/GpuMemoryAllocator.h"

#include <D3D12MemAlloc.h>
#include <d3d12.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

struct D3D12GpuAllocationRecord final : GpuAllocationRecord
{
	ComPtr<D3D12MA::Allocation> Allocation;
	ComPtr<ID3D12Resource> Resource;
};
