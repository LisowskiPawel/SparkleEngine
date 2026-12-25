#pragma once

#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/Resources/RhiTextureUpload.h"
#include "RHI/Public/RHIAPI.h"

#include <cstddef>
#include <span>
#include <string_view>

class RhiCommandList;

class SPARKLE_RHI_API RhiUploadService
{
public:
	virtual ~RhiUploadService() noexcept;
	RhiUploadService(const RhiUploadService&) = delete;
	RhiUploadService& operator=(const RhiUploadService&) = delete;
	RhiUploadService(RhiUploadService&&) = delete;
	RhiUploadService& operator=(RhiUploadService&&) = delete;

	virtual bool UploadBuffer(RhiCommandList& commandList, RhiOwnedResourceHandle destination, std::span<const std::byte> data, RhiResourceState finalState, std::wstring_view debugName) = 0;

	virtual bool UploadTexture(
		RhiCommandList& commandList,
		RhiOwnedResourceHandle destination,
		const RhiTextureUploadDesc& textureUpload,
		RhiResourceState finalState,
		std::wstring_view debugName) = 0;

protected:
	RhiUploadService() noexcept = default;
};
