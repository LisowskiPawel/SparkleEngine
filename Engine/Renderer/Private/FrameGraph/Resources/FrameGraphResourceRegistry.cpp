#include "FrameGraph/FrameGraphResourceRegistry.h"

#include <cassert>
#include <utility>

FrameGraphResourceHandle FrameGraphResourceRegistry::RegisterTexture(
	const FrameGraphTextureDesc& desc,
	FrameGraphResourceKind kind,
	FrameGraphResourceOwnership ownership,
	ResourceState initialState) noexcept
{
	FrameGraphResourceMetadata& metadata = RegisterMetadata(kind, ownership, desc.name, initialState);
	metadata.textureDesc = desc;
	return metadata.handle;
}

FrameGraphResourceHandle FrameGraphResourceRegistry::RegisterBuffer(const FrameGraphBufferDesc& desc, FrameGraphResourceOwnership ownership, ResourceState initialState) noexcept
{
	FrameGraphResourceMetadata& metadata = RegisterMetadata(FrameGraphResourceKind::Buffer, ownership, desc.name, initialState);
	metadata.bufferDesc = desc;
	return metadata.handle;
}

FrameGraphResourceHandle FrameGraphResourceRegistry::RegisterPersistentAccelerationStructure(std::string_view name, ResourceState initialState) noexcept
{
	return RegisterMetadata(FrameGraphResourceKind::AccelerationStructure, FrameGraphResourceOwnership::ExternalPersistent, name, initialState).handle;
}

void FrameGraphResourceRegistry::SetBoundaryStates(FrameGraphResourceHandle handle, ResourceState initialState, ResourceState finalState) noexcept
{
	FrameGraphResourceMetadata& metadata = GetMetadata(handle);
	metadata.initialState = initialState;
	metadata.finalState = finalState;
}

void FrameGraphResourceRegistry::SetExternalContentsProduced(FrameGraphResourceHandle handle, bool bHasBeenProduced) noexcept
{
	GetMetadata(handle).bHasExternalContents = bHasBeenProduced;
}

bool FrameGraphResourceRegistry::IsRegistered(FrameGraphResourceHandle handle) const noexcept
{
	return handle.IsValid() && handle.index < m_resources.size();
}

FrameGraphResourceMetadata& FrameGraphResourceRegistry::GetMetadata(FrameGraphResourceHandle handle) noexcept
{
	assert(IsRegistered(handle) && "FrameGraph resource handle is not registered.");
	return m_resources[handle.index].metadata;
}

const FrameGraphResourceMetadata& FrameGraphResourceRegistry::GetMetadata(FrameGraphResourceHandle handle) const noexcept
{
	return GetResource(handle).metadata;
}

const FrameGraphResourceRegistry::Entry& FrameGraphResourceRegistry::GetResource(FrameGraphResourceHandle handle) const noexcept
{
	assert(IsRegistered(handle) && "FrameGraph resource handle is not registered.");
	return m_resources[handle.index];
}

FrameGraphResourceMetadata& FrameGraphResourceRegistry::RegisterMetadata(
	FrameGraphResourceKind kind,
	FrameGraphResourceOwnership ownership,
	std::string_view debugName,
	ResourceState initialState) noexcept
{
	const FrameGraphResourceHandle handle{static_cast<std::uint32_t>(m_resources.size())};
	assert(handle.IsValid());
	FrameGraphResourceMetadata metadata{
		.handle = handle,
		.kind = kind,
		.ownership = ownership,
		.initialState = initialState,
		.finalState = initialState,
		.debugName = std::string(debugName)
	};
	return m_resources.emplace_back(Entry{.metadata = std::move(metadata), .access = {}, .runtimeState = initialState}).metadata;
}
