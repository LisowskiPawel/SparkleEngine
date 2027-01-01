// A texture as the GPU holds it.

#include "PCH.h"
#include "Textures/GpuTexture.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Descriptors/RhiDescriptorAllocator.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Resources/RhiResourceAllocator.h"
#include "RHI/Public/Resources/RhiStagingUploader.h"

#include <format>
#include <string>
#include <string_view>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_gpuTextureLogger, "Renderer.GpuTexture");

static void Require(bool bCondition, std::string_view step, const std::filesystem::path& name)
{
	if (!bCondition)
	{
		const auto nameText = name.string();
		const std::string message = std::format("Texture {} failed for '{}'.", step, nameText);
		Diagnostics::Fatal(g_gpuTextureLogger, __FILE__, __LINE__, message);
	}
}

GpuTexture CreateGpuTexture(DynamicRhi& dynamicRhi, RhiCommandList& commandList, const std::filesystem::path& name, const RhiTextureUploadDesc& pixels)
{
	GpuTexture
		texture{.Width = pixels.Width, .Height = pixels.Height, .ArraySize = pixels.ArraySize, .Dimension = pixels.Dimension, .Format = pixels.Format, .EstimatedByteSize = pixels.GetPayload().size()};

	const std::wstring debugName = name.filename().wstring();
	const RhiTextureResourceDesc
		desc{.Width = pixels.Width, .Height = pixels.Height, .Format = pixels.Format, .MipLevels = pixels.MipCount, .ArraySize = pixels.ArraySize, .Dimension = pixels.Dimension};
	const RhiResourceState initialState = commandList.GetQueueType() == RhiQueueType::Copy ? RhiResourceState::Common : RhiResourceState::CopyDest;
	RhiResourceAllocator& resources = dynamicRhi.GetResourceAllocator();
	texture.Resource = resources.CreateTextureResource(desc, initialState, RhiMemoryResidencyClass::DeviceLocal, debugName);
	Require(static_cast<bool>(texture.Resource), "resource creation", name);

	const bool bUploaded = dynamicRhi.GetStagingUploader().UploadTexture(commandList, texture.Resource, pixels, RhiResourceState::ShaderResource, debugName);
	Require(bUploaded, "upload", name);

	const RhiResourceHandle resource = resources.GetResourceHandle(texture.Resource);
	const RhiTextureViewRange allTexels{.MostDetailedMip = 0, .MipCount = pixels.MipCount, .FirstArraySlice = 0, .ArraySize = pixels.ArraySize};
	const RhiResourceViewDesc viewDesc = RhiResourceViewDesc::TextureShaderResource(resource, pixels.Format, allTexels, pixels.Dimension);
	texture.ShaderResourceView = dynamicRhi.GetDescriptorAllocator().CreateResourceView(viewDesc);
	Require(static_cast<bool>(texture.ShaderResourceView), "shader-resource view creation", name);
	return texture;
}

void ReleaseGpuTexture(DynamicRhi& dynamicRhi, GpuTexture& texture) noexcept
{
	const bool bHasTexture = static_cast<bool>(texture);
	if (bHasTexture)
	{
		dynamicRhi.GetDescriptorAllocator().ReleaseResourceView(texture.ShaderResourceView);
		dynamicRhi.GetResourceAllocator().ReleaseOwnedResource(texture.Resource);
		texture = {};
	}
}
