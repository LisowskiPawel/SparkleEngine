#include "RHI/Public/Resources/RhiResourceService.h"

#include "Validation/RhiValidation.h"

RhiOwnedResourceHandle RhiResourceService::CreateHostUploadBuffer(const RhiBufferResourceDesc& desc, const void* data, std::wstring_view debugName)
{
	const bool bRequiresStride = desc.Kind == RhiBufferKind::Vertex || desc.Kind == RhiBufferKind::Structured;
	const bool bInvalidStride = bRequiresStride && desc.StrideInBytes == 0;
	if (data == nullptr || desc.SizeInBytes == 0 || bInvalidStride)
	{
		return {};
	}

	const RhiOwnedResourceHandle resource = CreateBufferResource(desc, RhiResourceState::Common, RhiMemoryResidencyClass::HostUpload, debugName);
	if (!resource)
	{
		return {};
	}
	if (!WriteBufferResource(resource, 0, data, static_cast<std::size_t>(desc.SizeInBytes)))
	{
		ReleaseOwnedResource(resource);
		return {};
	}

	return resource;
}

RhiOwnedResourceHandle RhiResourceService::CreateTlasInstanceBuffer(std::span<const RhiRayTracingInstanceDesc> instances, std::wstring_view debugName)
{
	if (!RhiValidation::IsRayTracingInstanceListUsable(instances))
	{
		return {};
	}

	// An empty TLAS still needs a valid instance address.
	const RhiRayTracingInstanceDesc emptyInstance{.InstanceMask = 0};
	const auto uploaded = instances.empty() ? std::span(&emptyInstance, 1) : instances;
	const RhiBufferResourceDesc desc{.SizeInBytes = uploaded.size_bytes(), .bAllowRayTracingBuildInput = true};
	return CreateHostUploadBuffer(desc, uploaded.data(), debugName);
}
