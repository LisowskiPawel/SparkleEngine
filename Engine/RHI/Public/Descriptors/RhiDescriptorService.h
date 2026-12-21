#pragma once

#include "../Bindings/RenderBindingSet.h"
#include "../Descriptors/RhiDescriptorHandles.h"
#include "../Resources/RhiResourceView.h"
#include "../Samplers/RhiSamplerDesc.h"
#include "../RHIAPI.h"

#include <cstdint>
#include <memory>

class RenderCommandList;
class RenderDeviceServices;
class RhiInteropService;
enum class ResourceState : std::uint8_t;
struct NativeTextureViewInfo;

class SPARKLE_RHI_API RhiDescriptorService
{
public:
	virtual ~RhiDescriptorService() noexcept;
	RhiDescriptorService(const RhiDescriptorService&) = delete;
	RhiDescriptorService& operator=(const RhiDescriptorService&) = delete;
	RhiDescriptorService(RhiDescriptorService&&) = delete;
	RhiDescriptorService& operator=(RhiDescriptorService&&) = delete;

	virtual std::unique_ptr<RenderBindingSet> CreateBindingSet(const RenderBindingSetDesc& desc) = 0;
	virtual void BindGlobalDescriptorState(RenderCommandList& commandList) const noexcept = 0;
	virtual RhiDescriptorTableHandle AllocateDescriptorTable(ERhiDescriptorAllocatorType descriptorType, std::uint32_t descriptorCount) = 0;
	virtual void ReleaseDescriptorTable(RhiDescriptorTableHandle tableHandle) noexcept = 0;
	virtual RhiDescriptorTableBinding GetSharedSamplerBinding(const RhiSamplerDesc& samplerDesc) const noexcept = 0;
	virtual RhiResourceViewHandle CreateResourceView(const RhiResourceViewDesc& desc) = 0;
	virtual bool WriteResourceView(RhiDescriptorTableHandle tableHandle, std::uint32_t descriptorIndex, RhiResourceViewHandle view) noexcept = 0;
	virtual void ReleaseResourceView(RhiResourceViewHandle view) noexcept = 0;
	virtual RhiCpuDescriptorHandle GetResourceViewCpuHandle(RhiResourceViewHandle view) const noexcept = 0;
	virtual RhiGpuDescriptorHandle GetResourceViewGpuHandle(RhiResourceViewHandle view) const noexcept = 0;

protected:
	RhiDescriptorService() noexcept = default;

private:
	friend class RenderDeviceServices;
	friend class RhiInteropService;
	virtual void BeginFrame(std::uint32_t frameIndex) noexcept = 0;
	virtual NativeTextureViewInfo ResolveNativeTextureViewInfo(RhiResourceViewHandle view, RhiResourceHandle resource, ResourceState state) const noexcept = 0;
};
