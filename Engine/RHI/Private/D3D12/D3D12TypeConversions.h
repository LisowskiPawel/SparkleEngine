#pragma once

#include "Formats/CompareOp.h"
#include "Formats/PixelFormat.h"
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Interop/ResourceState.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"
#include "RHI/Public/RayTracing/RhiTlasDesc.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <d3d12.h>

class D3D12TypeConversions final
{
public:
	static DXGI_FORMAT ToDxgiFormat(PixelFormat format) noexcept;
	static DXGI_FORMAT ToDxgiShaderResourceViewFormat(PixelFormat format) noexcept;
	static D3D12_COMPARISON_FUNC ToComparisonFunc(CompareOp compareOp) noexcept;
	static ID3D12GraphicsCommandList* ToGraphicsCommandList(NativeGraphicsCommandListHandle handle) noexcept;
	static ID3D12Resource* ToResource(RhiResourceHandle handle) noexcept;
	static D3D12_CPU_DESCRIPTOR_HANDLE ToCpuDescriptor(RhiCpuDescriptorHandle handle) noexcept;
	static D3D12_GPU_DESCRIPTOR_HANDLE ToGpuDescriptor(RhiGpuDescriptorHandle handle) noexcept;
	static D3D12_DESCRIPTOR_HEAP_TYPE ToDescriptorHeapType(ERhiDescriptorAllocatorType descriptorType) noexcept;
	static D3D12_RESOURCE_STATES ToResourceStates(ResourceState state) noexcept;
	static D3D12_PRIMITIVE_TOPOLOGY ToPrimitiveTopology(RhiPrimitiveTopology topology) noexcept;
	static DXGI_FORMAT ToIndexFormat(RhiIndexFormat format) noexcept;
	static D3D12_RAYTRACING_GEOMETRY_DESC BuildTriangleGeometry(
		const RhiRayTracingGeometryDesc& geometry,
		D3D12_GPU_VIRTUAL_ADDRESS vertices = 0,
		D3D12_GPU_VIRTUAL_ADDRESS indices = 0) noexcept;
	static D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS BuildBlasInputs(const D3D12_RAYTRACING_GEOMETRY_DESC& geometry) noexcept;
	static D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS BuildTlasInputs(
		std::uint32_t count,
		ERhiTlasBuildMode mode,
		D3D12_GPU_VIRTUAL_ADDRESS instances = 0) noexcept;
	static D3D12_RESOURCE_DESC BuildTextureResourceDesc(const RhiTextureResourceDesc& desc) noexcept;
	static D3D12_RESOURCE_DESC BuildBufferResourceDesc(const RhiBufferResourceDesc& desc) noexcept;
	static D3D12_CLEAR_VALUE BuildClearValue(const RhiOptimizedClearValue& clearValue) noexcept;

private:
	D3D12TypeConversions() = delete;

	~D3D12TypeConversions() = delete;
};
