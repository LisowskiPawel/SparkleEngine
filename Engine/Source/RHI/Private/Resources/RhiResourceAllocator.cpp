// Creates buffers and textures, and releases them once the GPU has finished with them.

#include "RHI/Public/Resources/RhiResourceAllocator.h"

#include "Memory/GpuMemoryAllocator.h"
#include "Validation/RhiValidation.h"

// Clients may leave a resource unnamed; captures and validation messages still need something to show.
static std::wstring_view NameOr(std::wstring_view debugName, std::wstring_view fallback) noexcept
{
	const auto nameOr = debugName.empty() ? fallback : debugName;
	return nameOr;
}

RhiResourceAllocator::RhiResourceAllocator(GpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept :
	m_memoryAllocator(memoryAllocator),
	m_capabilities(capabilities)
{
}

RhiResourceAllocator::~RhiResourceAllocator() noexcept = default;

RhiOwnedResourceHandle RhiResourceAllocator::CreateTextureResource(
	const RhiTextureResourceDesc& desc,
	RhiResourceState initialState,
	RhiMemoryResidencyClass residencyClass,
	std::wstring_view debugName)
{
	const bool bIsTextureResourceDescUsable = RhiValidation::IsTextureResourceDescUsable(m_capabilities, desc);
	if (!bIsTextureResourceDescUsable)
	{
		return {};
	}

	const std::wstring_view textureName = NameOr(debugName, L"TextureResource");
	std::unique_ptr<GpuAllocationRecord> texture = CreateNativeTexture(desc, initialState, residencyClass, textureName);
	auto textureResource = ToOwnedResourceHandle(std::move(texture));
	return textureResource;
}

RhiOwnedResourceHandle RhiResourceAllocator::CreateBufferResource(const RhiBufferResourceDesc& desc, RhiMemoryResidencyClass residencyClass, std::wstring_view debugName)
{
	const bool bMissingSizeInBytes = desc.SizeInBytes == 0;
	if (bMissingSizeInBytes)
	{
		return {};
	}

	const std::wstring_view bufferName = NameOr(debugName, L"BufferResource");
	std::unique_ptr<GpuAllocationRecord> buffer = CreateNativeBuffer(desc, residencyClass, bufferName);
	auto bufferResource = ToOwnedResourceHandle(std::move(buffer));
	return bufferResource;
}

RhiOwnedResourceHandle RhiResourceAllocator::CreateHostUploadBuffer(const RhiBufferResourceDesc& desc, const void* data, std::wstring_view debugName)
{
	const bool bRequiresStride = desc.Kind == RhiBufferKind::Vertex || desc.Kind == RhiBufferKind::Structured;
	const bool bInvalidStride = bRequiresStride && desc.StrideInBytes == 0;
	const bool bMissingData = data == nullptr || desc.SizeInBytes == 0;
	const bool bInvalidData = bMissingData || bInvalidStride;
	if (bInvalidData)
	{
		return {};
	}

	const RhiOwnedResourceHandle resource = CreateBufferResource(desc, RhiMemoryResidencyClass::HostUpload, debugName);
	const bool bHasResource = static_cast<bool>(resource);
	if (!bHasResource)
	{
		return {};
	}

	const bool bWriteBufferResource = WriteBufferResource(resource, 0, data, static_cast<std::size_t>(desc.SizeInBytes));
	if (!bWriteBufferResource)
	{
		ReleaseOwnedResource(resource);
		return {};
	}

	return resource;
}

RhiOwnedResourceHandle RhiResourceAllocator::CreateTlasInstanceBuffer(std::span<const RhiRayTracingInstanceDesc> instances, std::wstring_view debugName)
{
	const bool bIsRayTracingInstanceListUsable = RhiValidation::IsRayTracingInstanceListUsable(instances);
	if (!bIsRayTracingInstanceListUsable)
	{
		return {};
	}

	// An empty TLAS still needs a valid instance address.
	const RhiRayTracingInstanceDesc emptyInstance{.InstanceMask = 0};
	const auto uploaded = instances.empty() ? std::span(&emptyInstance, 1) : instances;
	const RhiBufferResourceDesc desc{.SizeInBytes = uploaded.size_bytes(), .bAllowRayTracingBuildInput = true};
	auto* const uploadedData = uploaded.data();
	auto tlasInstanceBuffer = CreateHostUploadBuffer(desc, uploadedData, debugName);
	return tlasInstanceBuffer;
}

bool RhiResourceAllocator::WriteBufferResource(RhiOwnedResourceHandle resource, std::size_t destinationOffsetInBytes, const void* data, std::size_t sizeInBytes) noexcept
{
	GpuAllocationRecord* const buffer = GetGpuAllocationRecord(resource);
	const std::span<const std::byte> bytes(static_cast<const std::byte*>(data), sizeInBytes);
	const bool bHasData = data != nullptr && sizeInBytes != 0;
	const bool bCanWrite = buffer != nullptr && bHasData;
	const bool bWriteBufferResource = bCanWrite && m_memoryAllocator.WriteBuffer(*buffer, destinationOffsetInBytes, bytes);
	return bWriteBufferResource;
}

void RhiResourceAllocator::ReleaseOwnedResource(RhiOwnedResourceHandle resource) noexcept
{
	std::unique_ptr<GpuAllocationRecord> record(GetGpuAllocationRecord(resource));
	m_memoryAllocator.QueueDestroyResource(std::move(record));
	m_memoryAllocator.DrainCompletedReleases();
}

void RhiResourceAllocator::DrainCompletedResourceReleases() noexcept
{
	m_memoryAllocator.DrainCompletedReleases();
}

RhiResourceHandle RhiResourceAllocator::GetResourceHandle(RhiOwnedResourceHandle resource) const noexcept
{
	const GpuAllocationRecord* const record = GetGpuAllocationRecord(resource);
	const auto resourceHandle = record != nullptr ? record->Handle : RhiResourceHandle{};
	return resourceHandle;
}
