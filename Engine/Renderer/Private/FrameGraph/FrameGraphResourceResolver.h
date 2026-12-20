#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"
#include "RHI/Public/Resources/RhiResourceView.h"

#include <vector>

class RhiDescriptorService;
struct FrameGraphResourceMetadata;

struct FrameGraphResourceViewRequirements
{
	bool bRenderTarget = false;
	bool bShaderRead = false;
	bool bUnorderedAccess = false;
};

struct FrameGraphResourceAccess
{
	RhiResourceHandle resource = {};
	RhiResourceViewHandle renderTargetView = {};
	RhiResourceViewHandle depthStencilView = {};
	RhiResourceViewHandle shaderResourceView = {};
	RhiResourceViewHandle unorderedAccessView = {};
	bool bOwnsShaderResourceView = false;

	bool IsResolved() const noexcept { return static_cast<bool>(resource); }

	void EnsureViews(const FrameGraphResourceMetadata& metadata, FrameGraphResourceViewRequirements requirements, RhiDescriptorService& descriptors);
	void ReleaseViews(RhiDescriptorService& descriptors) noexcept;
};

class FrameGraphResourceResolver final
{
public:
	FrameGraphResourceResolver() = default;

	~FrameGraphResourceResolver() = default;

	FrameGraphResourceResolver(const FrameGraphResourceResolver&) = delete;
	FrameGraphResourceResolver& operator=(const FrameGraphResourceResolver&) = delete;
	FrameGraphResourceResolver(FrameGraphResourceResolver&&) = delete;
	FrameGraphResourceResolver& operator=(FrameGraphResourceResolver&&) = delete;

	void RegisterResource(FrameGraphResourceHandle handle) noexcept;
	void SetResolvedAccess(FrameGraphResourceHandle handle, const FrameGraphResourceAccess& access) noexcept;

	FrameGraphResourceAccess& GetResolvedAccess(FrameGraphResourceHandle handle) noexcept;
	const FrameGraphResourceAccess& GetResolvedAccess(FrameGraphResourceHandle handle) const noexcept;

private:
	std::vector<FrameGraphResourceAccess> m_resolvedAccessEntries;
};
