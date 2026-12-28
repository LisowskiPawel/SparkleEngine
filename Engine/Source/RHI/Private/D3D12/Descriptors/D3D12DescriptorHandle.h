// Addresses a run of descriptors in a D3D12 heap for the CPU and the GPU.

#pragma once

#include <d3d12.h>

struct D3D12DescriptorHandle final
{
	UINT Index = 0;
	UINT Increment = 0;
	D3D12_CPU_DESCRIPTOR_HANDLE Cpu = {};
	D3D12_GPU_DESCRIPTOR_HANDLE Gpu = {};

	bool IsValid() const noexcept
	{
		const bool bValid = Cpu.ptr != 0;
		return bValid;
	}

	D3D12_CPU_DESCRIPTOR_HANDLE GetCPU(UINT offset = 0) const noexcept
	{
		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = {Cpu.ptr + SIZE_T{Increment} * offset};
		return cpuHandle;
	}

	D3D12_GPU_DESCRIPTOR_HANDLE GetGPU(UINT offset = 0) const noexcept
	{
		const auto gpuHandle = Gpu.ptr ? D3D12_GPU_DESCRIPTOR_HANDLE{Gpu.ptr + UINT64{Increment} * offset} : D3D12_GPU_DESCRIPTOR_HANDLE{};
		return gpuHandle;
	}
};
