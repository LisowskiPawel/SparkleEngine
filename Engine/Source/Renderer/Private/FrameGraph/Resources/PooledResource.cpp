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
	m_access.Resource = resources.GetResourceHandle(m_resource);
}

// The device defers the release until the command lists that used the resource have completed.
PooledResource::~PooledResource()
{
	auto& descriptorService = m_dynamicRhi.GetDescriptorService();
	m_access.ReleaseViews(descriptorService);
	m_dynamicRhi.GetResourceService().ReleaseOwnedResource(m_resource);
}

RhiGpuDescriptorHandle PooledResource::GetShaderResourceView() const noexcept
{
	auto shaderResourceView = m_dynamicRhi.GetDescriptorService().GetResourceViewGpuHandle(m_access.ShaderResourceView);
	return shaderResourceView;
}

const FrameGraphPhysicalResource& PooledResource::EnsureViews(FrameGraphResourceViewRequirements views)
{
	RhiDescriptorService& descriptors = m_dynamicRhi.GetDescriptorService();
	const bool bIsBuffer = m_desc.IsBuffer();
	if (bIsBuffer)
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
	const bool bHasHistory = static_cast<bool>(history);
	if (!bHasHistory)
	{
		return false;
	}

	const RhiTextureResourceDesc& stored = history->GetDesc().Texture;
	const bool bSameExtent = stored.Width == desc.Extent.Width && stored.Height == desc.Extent.Height;
	const bool bHistoryValid = bSameExtent && stored.Format == desc.Format;
	return bHistoryValid;
}
