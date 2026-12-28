// A GPU texture or buffer that outlives the frame that created it, so a later frame or a history can use it again.

#include "FrameGraph/Resources/PooledResource.h"

#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Resources/RhiResourceService.h"

#include <string>

PooledResource::PooledResource(DynamicRhi& dynamicRhi, const PooledResourceDesc& desc, std::string_view name) :
	m_dynamicRhi(dynamicRhi),
	m_desc(desc),
	m_state(desc.IsBuffer() ? RhiResourceState::Common : RhiResourceState::Undefined)
{
	RhiResourceService& resources = m_dynamicRhi.GetResourceService();
	const std::wstring debugName(name.begin(), name.end());
	constexpr auto residency = RhiMemoryResidencyClass::DeviceLocalDedicated;
	m_resource = desc.IsBuffer() ? resources.CreateBufferResource(desc.Buffer, residency, debugName) : resources.CreateTextureResource(desc.Texture, m_state, residency, debugName);
	m_access.resource = resources.GetResourceHandle(m_resource);
}

// The device defers the release until the command lists that used the resource have completed.
PooledResource::~PooledResource()
{
	m_access.ReleaseViews(m_dynamicRhi.GetDescriptorService());
	m_dynamicRhi.GetResourceService().ReleaseOwnedResource(m_resource);
}

RhiGpuDescriptorHandle PooledResource::GetShaderResourceView() const noexcept
{
	return m_dynamicRhi.GetDescriptorService().GetResourceViewGpuHandle(m_access.shaderResourceView);
}

const FrameGraphPhysicalResource& PooledResource::EnsureViews(FrameGraphResourceViewRequirements views)
{
	RhiDescriptorService& descriptors = m_dynamicRhi.GetDescriptorService();
	if (m_desc.IsBuffer())
	{
		m_access.EnsureBufferViews(m_desc.Buffer.SizeInBytes, m_desc.Buffer.StrideInBytes, views, descriptors);
	}
	else
	{
		m_access.EnsureTextureViews(m_desc.Texture.Format, m_desc.Texture.bAllowDepthStencil, views, descriptors);
	}
	return m_access;
}

bool IsHistoryValid(const PooledResourceRef& history, const FrameGraphTextureDesc& desc) noexcept
{
	if (!history)
	{
		return false;
	}
	const RhiTextureResourceDesc& stored = history->GetDesc().Texture;
	const bool bSameExtent = stored.Width == desc.extent.Width && stored.Height == desc.extent.Height;
	return bSameExtent && stored.Format == desc.format;
}
