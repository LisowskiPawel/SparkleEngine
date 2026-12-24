#pragma once

#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/Resources/RhiTextureUpload.h"
#include "RHI/Public/RHIAPI.h"

#include <cstddef>
#include <span>
#include <string_view>

class RenderCommandList;

class SPARKLE_RHI_API RhiUploadService
{
public:
	virtual ~RhiUploadService() noexcept;
	RhiUploadService(const RhiUploadService&) = delete;
	RhiUploadService& operator=(const RhiUploadService&) = delete;
	RhiUploadService(RhiUploadService&&) = delete;
	RhiUploadService& operator=(RhiUploadService&&) = delete;

	virtual bool UploadBuffer(RenderCommandList& commandList, RhiOwnedResourceHandle destination, std::span<const std::byte> data, ResourceState finalState, std::wstring_view debugName) = 0;

	virtual bool UploadTexture(
		RenderCommandList& commandList,
		RhiOwnedResourceHandle destination,
		const RhiTextureUploadDesc& textureUpload,
		ResourceState finalState,
		std::wstring_view debugName) = 0;

protected:
	RhiUploadService() noexcept = default;
};
