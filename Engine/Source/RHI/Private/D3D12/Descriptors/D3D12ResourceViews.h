// Writes the D3D12 descriptor that a resource view description asks for.

#pragma once

#include <d3d12.h>

struct RhiResourceViewDesc;

D3D12_DESCRIPTOR_HEAP_TYPE GetD3D12ViewHeapType(const RhiResourceViewDesc& desc) noexcept;
void WriteD3D12ResourceView(ID3D12Device& device, const RhiResourceViewDesc& desc, D3D12_CPU_DESCRIPTOR_HANDLE destination) noexcept;
