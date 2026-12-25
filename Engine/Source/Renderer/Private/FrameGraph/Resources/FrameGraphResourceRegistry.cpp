#include "FrameGraph/FrameGraphResourceRegistry.h"

#include <cassert>
#include <utility>

FrameGraphResourceHandle FrameGraphResourceRegistry::RegisterTexture(
	const FrameGraphTextureDesc& desc,
	FrameGraphResourceKind kind,
	FrameGraphResourceOwnership ownership,
	RhiResourceState initialState) noexcept
{
	auto [metadata, bAdded] = FindOrRegisterMetadata(kind, ownership, desc.name, initialState);
	if (bAdded)
	{
		metadata.textureDesc = desc;
	}
	assert(ownership != FrameGraphResourceOwnership::Transient || metadata.textureDesc == desc);
	return metadata.handle;
}

FrameGraphResourceHandle FrameGraphResourceRegistry::RegisterBuffer(const FrameGraphBufferDesc& desc, FrameGraphResourceOwnership ownership, RhiResourceState initialState) noexcept
{
	auto [metadata, bAdded] = FindOrRegisterMetadata(FrameGraphResourceKind::Buffer, ownership, desc.name, initialState);
	if (bAdded)
	{
		metadata.bufferDesc = desc;
	}
	assert(ownership != FrameGraphResourceOwnership::Transient || metadata.bufferDesc == desc);
	return metadata.handle;
}

FrameGraphResourceHandle FrameGraphResourceRegistry::RegisterPersistentAccelerationStructure(std::string_view name, RhiResourceState initialState) noexcept
{
	return FindOrRegisterMetadata(FrameGraphResourceKind::AccelerationStructure, FrameGraphResourceOwnership::External, name, initialState).first.handle;
}

void FrameGraphResourceRegistry::SetBoundaryStates(FrameGraphResourceHandle handle, RhiResourceState initialState, RhiResourceState finalState) noexcept
{
	FrameGraphResourceMetadata& metadata = GetMetadata(handle);
	metadata.initialState = initialState;
	metadata.finalState = finalState;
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

std::pair<FrameGraphResourceMetadata&, bool> FrameGraphResourceRegistry::FindOrRegisterMetadata(
	FrameGraphResourceKind kind,
	FrameGraphResourceOwnership ownership,
	std::string_view debugName,
	RhiResourceState initialState) noexcept
{
	for (Entry& entry : m_resources)
	{
		auto& registered = entry.metadata;
		const bool bSameType = registered.kind == kind && registered.ownership == ownership;
		if (bSameType && registered.debugName == debugName)
		{
			return {registered, false};
		}
	}

	const FrameGraphResourceHandle handle{static_cast<std::uint32_t>(m_resources.size())};
	assert(handle.IsValid());
	FrameGraphResourceMetadata metadata{.handle = handle, .kind = kind, .ownership = ownership, .initialState = initialState, .finalState = initialState, .debugName = std::string(debugName)};
	m_resources.push_back({.metadata = std::move(metadata), .access = {}, .runtimeState = initialState});
	return {m_resources.back().metadata, true};
}
