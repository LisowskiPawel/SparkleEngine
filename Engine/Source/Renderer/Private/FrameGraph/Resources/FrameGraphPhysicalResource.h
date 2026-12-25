#pragma once

#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/Resources/RhiResourceView.h"

class RhiDescriptorService;
struct FrameGraphResourceMetadata;

struct FrameGraphResourceViewRequirements
{
	bool bRenderTarget = false;
	bool bShaderRead = false;
	bool bUnorderedAccess = false;

	bool operator==(const FrameGraphResourceViewRequirements&) const noexcept = default;
};

struct FrameGraphPhysicalResource
{
	RhiResourceHandle resource = {};
	RhiResourceViewHandle renderTargetView = {};
	RhiResourceViewHandle depthStencilView = {};
	RhiResourceViewHandle shaderResourceView = {};
	RhiResourceViewHandle unorderedAccessView = {};
	bool bOwnsShaderResourceView = false;

	void EnsureViews(const FrameGraphResourceMetadata& metadata, FrameGraphResourceViewRequirements requirements, RhiDescriptorService& descriptors);
	void ReleaseViews(RhiDescriptorService& descriptors) noexcept;
};
