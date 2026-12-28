// Addresses a run of descriptors in a D3D12 heap for the CPU and the GPU.

#pragma once

#include <d3d12.h>

struct D3D12DescriptorHandle final
{
	UINT Index = 0;
	UINT Increment = 0;
	D3D12_CPU_DESCRIPTOR_HANDLE Cpu = {};
	D3D12_GPU_DESCRIPTOR_HANDLE Gpu = {};

	bool IsValid() const noexcept { return Cpu.ptr != 0; }

	D3D12_CPU_DESCRIPTOR_HANDLE GetCPU(UINT offset = 0) const noexcept { return {Cpu.ptr + SIZE_T{Increment} * offset}; }

	D3D12_GPU_DESCRIPTOR_HANDLE GetGPU(UINT offset = 0) const noexcept { return Gpu.ptr ? D3D12_GPU_DESCRIPTOR_HANDLE{Gpu.ptr + UINT64{Increment} * offset} : D3D12_GPU_DESCRIPTOR_HANDLE{}; }
};
