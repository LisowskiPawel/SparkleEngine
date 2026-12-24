#pragma once

#include "../Bindings/RenderBindingSet.h"
#include "../Descriptors/RhiDescriptorHandles.h"
#include "../Resources/RhiResourceView.h"
#include "../Samplers/RhiSamplerDesc.h"
#include "../RHIAPI.h"

#include <cstdint>
#include <memory>
#include <span>

class RenderCommandList;
class RenderDeviceServices;
class RhiInteropService;
enum class ResourceState : std::uint8_t;
struct NativeTextureViewInfo;
struct RhiCapabilities;

class SPARKLE_RHI_API RhiDescriptorService
{
public:
	virtual ~RhiDescriptorService() noexcept;
	RhiDescriptorService(const RhiDescriptorService&) = delete;
	RhiDescriptorService& operator=(const RhiDescriptorService&) = delete;
	RhiDescriptorService(RhiDescriptorService&&) = delete;
	RhiDescriptorService& operator=(RhiDescriptorService&&) = delete;

	std::unique_ptr<RenderBindingSet> CreateBindingSet(std::span<const RhiResourceViewHandle> views);
	virtual void BindGlobalDescriptorState(RenderCommandList& commandList) const noexcept = 0;
	virtual RhiResourceViewHandle CreateResourceView(const RhiResourceViewDesc& desc) = 0;
	virtual void ReleaseResourceView(RhiResourceViewHandle view) noexcept = 0;
	virtual RhiCpuDescriptorHandle GetResourceViewCpuHandle(RhiResourceViewHandle view) const noexcept = 0;
	virtual RhiGpuDescriptorHandle GetResourceViewGpuHandle(RhiResourceViewHandle view) const noexcept = 0;

protected:
	explicit RhiDescriptorService(const RhiCapabilities& capabilities) noexcept;

private:
	friend class RenderDeviceServices;
	friend class RenderBindingSet;
	virtual RhiDescriptorTableHandle CreateDescriptorTable(std::span<const RhiResourceViewHandle> views) = 0;
	virtual void ReleaseDescriptorTable(RhiDescriptorTableHandle table) noexcept = 0;
	friend class RhiInteropService;
	virtual void BeginFrame(std::uint32_t frameIndex) noexcept = 0;
	virtual NativeTextureViewInfo ResolveNativeTextureViewInfo(RhiResourceViewHandle view, RhiResourceHandle resource, ResourceState state) const noexcept = 0;

	const RhiCapabilities& m_capabilities;
};
