#include "D3D12/RayTracing/D3D12TlasServices.h"

#include "D3D12/Device/D3D12Rhi.h"
#include "D3D12/Memory/D3D12GpuAllocation.h"
#include "D3D12/Memory/D3D12GpuMemoryAllocator.h"
#include "Validation/RhiContract.h"

#include <algorithm>
#include <memory>
#include <span>
#include <vector>

class D3D12TlasTranslation final
{
public:
	static D3D12_RAYTRACING_INSTANCE_FLAGS ToNativeInstanceFlags(RhiRayTracingInstanceFlags flags) noexcept
	{
		D3D12_RAYTRACING_INSTANCE_FLAGS nativeFlags = D3D12_RAYTRACING_INSTANCE_FLAG_NONE;
		if (HasFlag(flags, RhiRayTracingInstanceFlags::TriangleFacingCullDisable))
		{
			nativeFlags |= D3D12_RAYTRACING_INSTANCE_FLAG_TRIANGLE_CULL_DISABLE;
		}
		if (HasFlag(flags, RhiRayTracingInstanceFlags::ForceOpaque))
		{
			nativeFlags |= D3D12_RAYTRACING_INSTANCE_FLAG_FORCE_OPAQUE;
		}
		if (HasFlag(flags, RhiRayTracingInstanceFlags::ForceNonOpaque))
		{
			nativeFlags |= D3D12_RAYTRACING_INSTANCE_FLAG_FORCE_NON_OPAQUE;
		}
		return nativeFlags;
	}
};

D3D12TlasServices::D3D12TlasServices(D3D12Rhi& rhi, D3D12GpuMemoryAllocator& memoryAllocator) noexcept :
	m_rhi(&rhi),
	m_memoryAllocator(&memoryAllocator)
{
}

RhiRayTracingAccelerationStructurePrebuildInfo D3D12TlasServices::GetTlasPrebuildInfo(std::uint32_t instanceCount, ERhiTlasBuildFlags buildFlags) const noexcept
{
	if (m_rhi == nullptr || !m_rhi->GetRayTracingCapabilities().bSupportsAccelerationStructure)
	{
		return {};
	}

	D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS inputs{};
	inputs.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
	inputs.DescsLayout = D3D12_ELEMENTS_LAYOUT_ARRAY;
	inputs.Flags = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE;
	if (HasFlag(buildFlags, ERhiTlasBuildFlags::AllowUpdate))
	{
		inputs.Flags |= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_ALLOW_UPDATE;
	}
	inputs.NumDescs = (std::max)(instanceCount, 1u);

	D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO nativeInfo{};
	m_rhi->GetDevice()->GetRaytracingAccelerationStructurePrebuildInfo(&inputs, &nativeInfo);

	RhiRayTracingAccelerationStructurePrebuildInfo prebuildInfo{
		.ResultDataMaxSizeInBytes = nativeInfo.ResultDataMaxSizeInBytes,
		.ScratchDataSizeInBytes = nativeInfo.ScratchDataSizeInBytes,
		.UpdateScratchDataSizeInBytes = nativeInfo.UpdateScratchDataSizeInBytes
	};

	return prebuildInfo;
}

RhiOwnedResourceHandle D3D12TlasServices::CreateTlasInstanceBuffer(const RhiRayTracingInstanceDesc* instances, std::uint32_t instanceCount, std::wstring_view debugName)
{
	const bool bTlasInstancesMemoryAllocator = m_rhi == nullptr || m_memoryAllocator == nullptr;
	const bool bInvalidTlasInstances = bTlasInstancesMemoryAllocator || (!RhiContract::IsRayTracingInstanceListUsable(instances, instanceCount));

	if (bInvalidTlasInstances)
	{
		return {};
	}

	std::vector<D3D12_RAYTRACING_INSTANCE_DESC> nativeInstances((std::max)(instanceCount, 1u));
	for (std::uint32_t instanceIndex = 0; instanceIndex < instanceCount; ++instanceIndex)
	{
		D3D12_RAYTRACING_INSTANCE_DESC& nativeInstance = nativeInstances[instanceIndex];
		const RhiRayTracingInstanceDesc& source = instances[instanceIndex];
		for (std::uint32_t transformIndex = 0; transformIndex < source.Transform.size(); ++transformIndex)
		{
			nativeInstance.Transform[transformIndex / 4][transformIndex % 4] = source.Transform[transformIndex];
		}
		nativeInstance.InstanceID = source.InstanceID;
		nativeInstance.InstanceMask = source.InstanceMask;
		nativeInstance.InstanceContributionToHitGroupIndex = source.InstanceContributionToHitGroupIndex;
		nativeInstance.Flags = D3D12TlasTranslation::ToNativeInstanceFlags(source.Flags);
		nativeInstance.AccelerationStructure = source.AccelerationStructure;
	}

	const auto bytes = std::as_bytes(std::span(nativeInstances));
	const auto bufferName = debugName.empty() ? L"RayTracingTlasInstanceBuffer" : debugName;
	auto ownedRecord = m_memoryAllocator->CreateInitializedUploadBuffer(bytes, RhiMemoryCategory::RayTracing, bufferName);
	return MakeD3D12OwnedResourceHandle(std::move(ownedRecord));
}
