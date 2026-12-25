#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "FrameGraph/FrameGraphRenderTargetBindings.h"
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <cstdint>

class FrameGraph;
class RhiBindingLayout;
class PassParameterSet;
enum class RhiBindPoint : std::uint8_t;
class RhiCommandList;
class DynamicRhi;
struct NativeTextureViewInfo;

class FrameGraphPassResources final
{
public:
	explicit FrameGraphPassResources(const FrameGraph& frameGraph) noexcept;
	void BeginRasterPass(RhiCommandList& commandList, const FrameGraphRenderTargetBindings& rasterPass) const noexcept;
	void CopyTexture(RhiCommandList& commandList, FrameGraphTextureHandle destinationHandle, FrameGraphTextureHandle sourceHandle) const noexcept;
	NativeTextureViewInfo ResolveNativeTextureView(FrameGraphTextureHandle handle, RhiResourceState state) const noexcept;
	RhiGpuDescriptorHandle ResolveShaderResourceView(FrameGraphResourceHandle handle) const noexcept;
	RhiGpuDescriptorHandle ResolveUnorderedAccessView(FrameGraphResourceHandle handle) const noexcept;
	RhiResourceHandle ResolveAccelerationStructure(FrameGraphResourceHandle handle) const noexcept;
	void BindGlobalDescriptorState(RhiCommandList& commandList) const noexcept;

private:
	friend void BindPassParameters(
		RhiCommandList& commandList,
		const FrameGraphPassResources& resources,
		const RhiBindingLayout& layout,
		const PassParameterSet& parameterSet,
		RhiBindPoint domain);
	DynamicRhi& GetDynamicRhi() const noexcept;
	RhiCpuDescriptorHandle ResolveRenderTargetView(FrameGraphResourceHandle handle) const noexcept;
	RhiCpuDescriptorHandle ResolveDepthStencilView(FrameGraphResourceHandle handle) const noexcept;
	const FrameGraph& m_frameGraph;
};
