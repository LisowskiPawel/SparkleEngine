// A GPU texture or buffer that outlives the frame that created it, so a later frame or a history can use it again.

#pragma once

#include "FrameGraph/FrameGraphTextureDesc.h"
#include "FrameGraph/Resources/FrameGraphPhysicalResource.h"
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceState.h"

#include <memory>
#include <string_view>

class DynamicRhi;

// A buffer when the buffer size is set, otherwise a texture.
struct PooledResourceDesc final
{
	RhiTextureResourceDesc Texture = {};
	RhiBufferResourceDesc Buffer = {};

	bool IsBuffer() const noexcept
	{
		const bool bBuffer = Buffer.SizeInBytes != 0;
		return bBuffer;
	}

	bool operator==(const PooledResourceDesc&) const noexcept = default;
};

class PooledResource final
{
public:
	PooledResource(DynamicRhi& dynamicRhi, const PooledResourceDesc& desc, std::string_view name);
	~PooledResource();

	PooledResource(const PooledResource&) = delete;
	PooledResource& operator=(const PooledResource&) = delete;
	PooledResource(PooledResource&&) = delete;
	PooledResource& operator=(PooledResource&&) = delete;

	const PooledResourceDesc& GetDesc() const noexcept { return m_desc; }

	RhiResourceHandle GetResource() const noexcept { return m_access.Resource; }

	RhiGpuDescriptorHandle GetShaderResourceView() const noexcept;
	const FrameGraphPhysicalResource& EnsureViews(FrameGraphResourceViewRequirements views);

	// The state the last recorded command leaves the resource in.
	RhiResourceState GetState() const noexcept { return m_state; }

	void SetState(RhiResourceState state) noexcept { m_state = state; }

private:
	DynamicRhi& m_dynamicRhi;
	PooledResourceDesc m_desc;
	RhiOwnedResourceHandle m_resource = {};
	FrameGraphPhysicalResource m_access = {};
	RhiResourceState m_state;
};

using PooledResourceRef = std::shared_ptr<PooledResource>;

// A history is usable when a previous frame stored it and it still has the extent and format this frame declares.
bool IsHistoryValid(const PooledResourceRef& history, const FrameGraphTextureDesc& desc) noexcept;
