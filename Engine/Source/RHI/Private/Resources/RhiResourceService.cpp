// Creates buffers and textures, and releases them once the GPU has finished with them.

#include "RHI/Public/Resources/RhiResourceService.h"

#include "Memory/GpuMemoryAllocator.h"
#include "Validation/RhiValidation.h"

// Clients may leave a resource unnamed; captures and validation messages still need something to show.
static std::wstring_view NameOr(std::wstring_view debugName, std::wstring_view fallback) noexcept
{
	return debugName.empty() ? fallback : debugName;
}

RhiResourceService::RhiResourceService(GpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept :
	m_memoryAllocator(memoryAllocator),
	m_capabilities(capabilities)
{
}

RhiResourceService::~RhiResourceService() noexcept = default;

RhiOwnedResourceHandle RhiResourceService::CreateTextureResource(const RhiTextureResourceDesc& desc, RhiResourceState initialState, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName)
{
	if (!RhiValidation::IsTextureResourceDescUsable(m_capabilities, desc))
	{
		return {};
	}

	const std::wstring_view textureName = NameOr(debugName, L"TextureResource");
	std::unique_ptr<GpuAllocationRecord> texture = CreateNativeTexture(desc, initialState, residencyClass, textureName);
	return ToOwnedResourceHandle(std::move(texture));
}

RhiOwnedResourceHandle RhiResourceService::CreateBufferResource(const RhiBufferResourceDesc& desc, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName)
{
	if (desc.SizeInBytes == 0)
	{
		return {};
	}

	const std::wstring_view bufferName = NameOr(debugName, L"BufferResource");
	std::unique_ptr<GpuAllocationRecord> buffer = CreateNativeBuffer(desc, residencyClass, bufferName);
	return ToOwnedResourceHandle(std::move(buffer));
}

RhiOwnedResourceHandle RhiResourceService::CreateHostUploadBuffer(const RhiBufferResourceDesc& desc, const void* data, std::wstring_view debugName)
{
	const bool bRequiresStride = desc.Kind == RhiBufferKind::Vertex || desc.Kind == RhiBufferKind::Structured;
	const bool bInvalidStride = bRequiresStride && desc.StrideInBytes == 0;
	if (data == nullptr || desc.SizeInBytes == 0 || bInvalidStride)
	{
		return {};
	}

	const RhiOwnedResourceHandle resource = CreateBufferResource(desc, RhiMemoryResidencyClass::HostUpload, debugName);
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

bool RhiResourceService::WriteBufferResource(RhiOwnedResourceHandle resource, std::size_t destinationOffsetInBytes, const void* data, std::size_t sizeInBytes) noexcept
{
	GpuAllocationRecord* const buffer = GetGpuAllocationRecord(resource);
	const std::span<const std::byte> bytes(static_cast<const std::byte*>(data), sizeInBytes);
	return buffer != nullptr && data != nullptr && sizeInBytes != 0 && m_memoryAllocator.WriteBuffer(*buffer, destinationOffsetInBytes, bytes);
}

void RhiResourceService::ReleaseOwnedResource(RhiOwnedResourceHandle resource) noexcept
{
	std::unique_ptr<GpuAllocationRecord> record(GetGpuAllocationRecord(resource));
	m_memoryAllocator.QueueDestroyResource(std::move(record));
	m_memoryAllocator.DrainCompletedReleases();
}

void RhiResourceService::DrainCompletedResourceReleases() noexcept
{
	m_memoryAllocator.DrainCompletedReleases();
}

RhiResourceHandle RhiResourceService::GetResourceHandle(RhiOwnedResourceHandle resource) const noexcept
{
	const GpuAllocationRecord* const record = GetGpuAllocationRecord(resource);
	return record != nullptr ? record->Handle : RhiResourceHandle{};
}
