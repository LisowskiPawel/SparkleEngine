// Creates and releases the GPU form of a decoded texture.

#pragma once

#include "Textures/GpuTexture.h"

#include <filesystem>

class RhiCommandList;
class RhiDescriptorService;
class RhiResourceService;
class RhiUploadService;
struct RhiTextureUploadDesc;

class GpuTextureFactory final
{
public:
	GpuTextureFactory(RhiResourceService& resourceService, RhiDescriptorService& descriptorService, RhiUploadService& uploadService) noexcept;

	GpuTexture Create(const std::filesystem::path& texturePath, const RhiTextureUploadDesc& textureUpload, RhiCommandList& commandList) const;
	void Release(GpuTexture& texture) const noexcept;

private:
	RhiResourceService& m_resourceService;
	RhiDescriptorService& m_descriptorService;
	RhiUploadService& m_uploadService;
};
