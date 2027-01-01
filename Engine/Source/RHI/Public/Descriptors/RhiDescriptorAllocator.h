// Creates resource views and the descriptor tables that bind them to shaders.

#pragma once

#include "RHI/Public/Bindings/RhiBindingSet.h"
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/Descriptors/RhiDescriptorSlots.h"
#include "RHI/Public/Resources/RhiResourceView.h"
#include "RHI/Public/RHIAPI.h"

#include <cstdint>
#include <memory>
#include <span>

class DynamicRhi;
class RhiCommandList;
class RhiDeviceResources;
enum class RhiResourceState : std::uint8_t;
struct NativeTextureViewInfo;
struct RhiCapabilities;

class SPARKLE_RHI_API RhiDescriptorAllocator
{
public:
	virtual ~RhiDescriptorAllocator() noexcept;
	RhiDescriptorAllocator(const RhiDescriptorAllocator&) = delete;
	RhiDescriptorAllocator& operator=(const RhiDescriptorAllocator&) = delete;
	RhiDescriptorAllocator(RhiDescriptorAllocator&&) = delete;
	RhiDescriptorAllocator& operator=(RhiDescriptorAllocator&&) = delete;

	std::unique_ptr<RhiBindingSet> CreateBindingSet(std::span<const RhiResourceViewHandle> views);

	// Sets what descriptors need on a command list before its first binding; nothing on a backend without descriptor heaps.
	virtual void BindGlobalDescriptorState(RhiCommandList& commandList) const noexcept;

	// A description that no backend can express, or a full allocator, gives a null handle.
	RhiResourceViewHandle CreateResourceView(const RhiResourceViewDesc& desc);

	// The view outlives the frames in flight that may use it.
	void ReleaseResourceView(RhiResourceViewHandle view) noexcept;
	virtual RhiCpuDescriptorHandle GetResourceViewCpuHandle(RhiResourceViewHandle view) const noexcept = 0;
	virtual RhiGpuDescriptorHandle GetResourceViewGpuHandle(RhiResourceViewHandle view) const noexcept = 0;

protected:
	explicit RhiDescriptorAllocator(const RhiCapabilities& capabilities) noexcept;

	// Destroys the views and tables whose last frame has completed.
	virtual void BeginFrame(std::uint32_t frameIndex) noexcept;

	RhiDescriptorSlots m_resourceViewSlots;
	RhiDescriptorSlots m_descriptorTableSlots;

private:
	friend class DynamicRhi;
	friend class RhiBindingSet;
	friend class RhiDeviceResources;

	RhiDescriptorTableHandle CreateDescriptorTable(std::span<const RhiResourceViewHandle> views);
	void ReleaseDescriptorTable(RhiDescriptorTableHandle table) noexcept;

	// Native objects live in the slot that the allocator assigned; a failed creation leaves the slot free.
	virtual bool CreateNativeView(std::uint32_t slot, const RhiResourceViewDesc& desc) = 0;
	virtual void DestroyNativeView(std::uint32_t slot) noexcept = 0;
	virtual bool CreateNativeTable(std::uint32_t slot, std::span<const std::uint32_t> viewSlots) = 0;
	virtual void DestroyNativeTable(std::uint32_t slot) noexcept = 0;

	// For a backend whose recording threads resolve descriptors: gives them the ones that exist now.
	virtual void RefreshRecordingSnapshot() noexcept;
	virtual NativeTextureViewInfo ResolveNativeTextureViewInfo(RhiResourceViewHandle view, RhiResourceHandle resource, RhiResourceState state) const noexcept = 0;

	const RhiCapabilities& m_capabilities;
};
