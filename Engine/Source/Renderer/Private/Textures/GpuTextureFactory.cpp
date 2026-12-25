// Creates and releases the GPU form of a decoded texture.

#include "PCH.h"
#include "Textures/GpuTextureFactory.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Resources/RhiResourceService.h"
#include "RHI/Public/Resources/RhiUploadService.h"
#include "Textures/CookedTextureLoader.h"

#include <format>
#include <string>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rendererTextureFactoryLogger, "Renderer.GpuTextureFactory");

GpuTextureFactory::GpuTextureFactory(RhiResourceService& resourceService, RhiDescriptorService& descriptorService, RhiUploadService& uploadService) noexcept :
	m_resourceService(resourceService),
	m_descriptorService(descriptorService),
	m_uploadService(uploadService)
{
}

GpuTexture GpuTextureFactory::Create(const std::filesystem::path& texturePath, const RhiTextureUploadDesc& textureUpload, RhiCommandList& commandList) const
{
	const std::wstring debugName = texturePath.filename().wstring();
	const RhiTextureResourceDesc resourceDesc{
		.Width = textureUpload.Width,
		.Height = textureUpload.Height,
		.Format = textureUpload.Format,
		.MipLevels = textureUpload.MipCount,
		.ArraySize = textureUpload.ArraySize,
		.Dimension = textureUpload.Dimension
	};
	const RhiResourceState initialState = commandList.GetQueueType() == RhiQueueType::Copy ? RhiResourceState::Common : RhiResourceState::CopyDest;
	RhiOwnedResourceHandle resource = m_resourceService.CreateTextureResource(resourceDesc, initialState, RhiMemoryResidencyClass::DeviceLocal, debugName);
	if (!resource)
	{
		const std::string message = std::format("Texture resource creation failed for '{}'.", texturePath.string());
		Diagnostics::Fatal(g_rendererTextureFactoryLogger, __FILE__, __LINE__, message);
	}

	if (!m_uploadService.UploadTexture(commandList, resource, textureUpload, RhiResourceState::ShaderResource, debugName))
	{
		m_resourceService.ReleaseOwnedResource(resource);
		const std::string message = std::format("Texture upload failed for '{}'.", texturePath.string());
		Diagnostics::Fatal(g_rendererTextureFactoryLogger, __FILE__, __LINE__, message);
	}

	const RhiResourceHandle nativeResource = m_resourceService.GetResourceHandle(resource);
	const RhiTextureViewRange viewRange{.MostDetailedMip = 0, .MipCount = textureUpload.MipCount, .FirstArraySlice = 0, .ArraySize = textureUpload.ArraySize};
	const RhiResourceViewDesc viewDesc = RhiResourceViewDesc::TextureShaderResource(nativeResource, textureUpload.Format, viewRange, textureUpload.Dimension);
	RhiResourceViewHandle shaderResourceView = m_descriptorService.CreateResourceView(viewDesc);
	if (!shaderResourceView)
	{
		m_resourceService.ReleaseOwnedResource(resource);
		const std::string message = std::format("Texture shader-resource view creation failed for '{}'.", texturePath.string());
		Diagnostics::Fatal(g_rendererTextureFactoryLogger, __FILE__, __LINE__, message);
	}

	return GpuTexture{
		.Resource = resource,
		.ShaderResourceView = shaderResourceView,
		.Width = textureUpload.Width,
		.Height = textureUpload.Height,
		.ArraySize = textureUpload.ArraySize,
		.Dimension = textureUpload.Dimension,
		.Format = textureUpload.Format,
		.MipCount = textureUpload.MipCount,
		.EstimatedByteSize = textureUpload.GetPayload().size()
	};
}

void GpuTextureFactory::Release(GpuTexture& texture) const noexcept
{
	if (texture.ShaderResourceView)
	{
		m_descriptorService.ReleaseResourceView(texture.ShaderResourceView);
	}
	if (texture.Resource)
	{
		m_resourceService.ReleaseOwnedResource(texture.Resource);
	}
	texture = {};
}
