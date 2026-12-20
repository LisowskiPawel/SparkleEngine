#pragma once

#include "FrameGraph/FrameGraphResourceTypes.h"

#include <string_view>
#include <vector>

class FrameGraphResourceRegistry final
{
public:
	FrameGraphResourceRegistry() = default;

	~FrameGraphResourceRegistry() = default;

	FrameGraphResourceRegistry(const FrameGraphResourceRegistry&) = delete;
	FrameGraphResourceRegistry& operator=(const FrameGraphResourceRegistry&) = delete;
	FrameGraphResourceRegistry(FrameGraphResourceRegistry&&) = delete;
	FrameGraphResourceRegistry& operator=(FrameGraphResourceRegistry&&) = delete;

	FrameGraphResourceHandle RegisterTexture(const FrameGraphTextureDesc& desc, FrameGraphResourceKind kind, FrameGraphResourceOwnership ownership, ResourceState initialState) noexcept;
	FrameGraphResourceHandle RegisterBuffer(const FrameGraphBufferDesc& desc, FrameGraphResourceOwnership ownership, ResourceState initialState) noexcept;
	FrameGraphResourceHandle RegisterPersistentAccelerationStructure(std::string_view name, ResourceState initialState) noexcept;
	void SetBoundaryStates(FrameGraphResourceHandle handle, ResourceState initialState, ResourceState finalState) noexcept;
	void SetExternalContentsProduced(FrameGraphResourceHandle handle, bool bHasBeenProduced) noexcept;
	bool IsRegistered(FrameGraphResourceHandle handle) const noexcept;

	FrameGraphResourceMetadata& GetMetadata(FrameGraphResourceHandle handle) noexcept;
	const FrameGraphResourceMetadata& GetMetadata(FrameGraphResourceHandle handle) const noexcept;

	const std::vector<FrameGraphResourceMetadata>& GetResources() const noexcept { return m_metadataEntries; }

private:
	FrameGraphResourceMetadata& RegisterMetadata(FrameGraphResourceKind kind, FrameGraphResourceOwnership ownership, std::string_view debugName, ResourceState initialState) noexcept;

	std::vector<FrameGraphResourceMetadata> m_metadataEntries;
};
