// Records the Vulkan copies that move staged data into buffers and textures.

#pragma once

#include "RHI/Public/Resources/RhiStagingUploader.h"

class VulkanStagingUploader final : public RhiStagingUploader
{
public:
	using RhiStagingUploader::RhiStagingUploader;

private:
	std::uint64_t GetBufferCapacity(const GpuAllocationRecord& destination) const noexcept override;
	void RecordBufferUpload(RhiCommandList& commandList, const GpuAllocationRecord& destination, const GpuAllocationRecord& staging, std::uint64_t sizeInBytes, RhiResourceState finalState) noexcept
		override;
	std::uint64_t GetTextureStagingSize(const GpuAllocationRecord& destination, const RhiTextureUploadDesc& textureUpload) const noexcept override;
	bool RecordTextureUpload(
		RhiCommandList& commandList,
		const GpuAllocationRecord& destination,
		const GpuAllocationRecord& staging,
		const RhiTextureUploadDesc& textureUpload,
		RhiResourceState finalState) override;
};
