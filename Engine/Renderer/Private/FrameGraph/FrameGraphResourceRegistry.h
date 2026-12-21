#pragma once

#include "FrameGraph/FrameGraphResourceAccess.h"
#include "FrameGraph/FrameGraphResourceTypes.h"

#include <string_view>
#include <utility>
#include <vector>

class FrameGraphResourceRegistry final
{
public:
	struct Entry final
	{
		FrameGraphResourceMetadata metadata;
		// Materialization and execution update these without editing resource declarations.
		mutable FrameGraphResourceAccess access;
		mutable ResourceState runtimeState;
	};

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

	const Entry& GetResource(FrameGraphResourceHandle handle) const noexcept;
	const std::vector<Entry>& GetResources() const noexcept { return m_resources; }

private:
	std::pair<FrameGraphResourceMetadata&, bool> FindOrRegisterMetadata(FrameGraphResourceKind kind, FrameGraphResourceOwnership ownership, std::string_view debugName,
	                                                                    ResourceState initialState) noexcept;

	std::vector<Entry> m_resources;
};
