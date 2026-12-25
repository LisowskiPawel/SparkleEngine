#pragma once

#include "Textures/RendererTexture.h"

#include <filesystem>

class RhiCommandList;
class RhiDescriptorService;
class RhiResourceService;
class RhiUploadService;
struct RhiTextureUploadDesc;

class RendererTextureFactory final
{
public:
	RendererTextureFactory(RhiResourceService& resourceService, RhiDescriptorService& descriptorService, RhiUploadService& uploadService) noexcept;

	RendererTexture Create(const std::filesystem::path& texturePath, const RhiTextureUploadDesc& textureUpload, RhiCommandList& commandList) const;
	void Release(RendererTexture& texture) const noexcept;

private:
	RhiResourceService& m_resourceService;
	RhiDescriptorService& m_descriptorService;
	RhiUploadService& m_uploadService;
};
