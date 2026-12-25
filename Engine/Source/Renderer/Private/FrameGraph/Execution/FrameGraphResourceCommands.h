#pragma once

#include "FrameGraph/FrameGraphResourceHandle.h"
#include "FrameGraph/FrameGraphRasterPass.h"
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Resources/RhiResourceHandles.h"

#include <cstdint>

class FrameGraph;
class RhiBindingLayout;
class PassParameterSet;
enum class ERhiBindPoint : std::uint8_t;
class RhiCommandList;
class RenderHardwareInterface;
struct NativeTextureViewInfo;
struct RhiNativeInteropRequest;

class FrameGraphResourceCommands final
{
public:
	explicit FrameGraphResourceCommands(const FrameGraph& frameGraph) noexcept;
	void BeginRasterPass(RhiCommandList& commandList, const FrameGraphRasterPass& rasterPass) const noexcept;
	void CopyTexture(RhiCommandList& commandList, FrameGraphTextureHandle destinationHandle, FrameGraphTextureHandle sourceHandle) const noexcept;
	NativeTextureViewInfo ResolveNativeTextureView(FrameGraphTextureHandle handle, ResourceState state, const RhiNativeInteropRequest& request) const noexcept;
	RhiGpuDescriptorHandle ResolveShaderResourceView(FrameGraphResourceHandle handle) const noexcept;
	RhiGpuDescriptorHandle ResolveUnorderedAccessView(FrameGraphResourceHandle handle) const noexcept;
	RhiResourceHandle ResolveAccelerationStructure(FrameGraphResourceHandle handle) const noexcept;
	void BindGlobalDescriptorState(RhiCommandList& commandList) const noexcept;

private:
	friend void BindPassParameters(
		RhiCommandList& commandList,
		const FrameGraphResourceCommands& resources,
		const RhiBindingLayout& layout,
		const PassParameterSet& parameterSet,
		ERhiBindPoint domain);
	RenderHardwareInterface& GetRenderHardwareInterface() const noexcept;
	RhiCpuDescriptorHandle ResolveRenderTargetView(FrameGraphResourceHandle handle) const noexcept;
	RhiCpuDescriptorHandle ResolveDepthStencilView(FrameGraphResourceHandle handle) const noexcept;
	const FrameGraph& m_frameGraph;
};
