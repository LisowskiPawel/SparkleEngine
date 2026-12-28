// One resource a frame declared and, once the graph executes, the GPU object behind it.

#pragma once

#include "FrameGraph/FrameGraphBufferDesc.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "FrameGraph/Resources/PooledResource.h"
#include "RHI/Public/Resources/RhiResourceState.h"

#include <cstdint>
#include <string>

enum class FrameGraphResourceKind : std::uint8_t
{
	BackBuffer,
	Texture,
	Buffer,
	AccelerationStructure
};

struct FrameGraphResource final
{
	FrameGraphResourceKind Kind = FrameGraphResourceKind::Texture;
	std::string DebugName;
	FrameGraphTextureDesc TextureDesc = {};
	FrameGraphBufferDesc BufferDesc = {};

	// Registered resources belong to someone else; the graph allocates every other resource from the pool.
	bool bExternal = false;
	// The state at the start of the frame. A registered resource that is not pooled returns to it when the frame ends.
	RhiResourceState InitialState = RhiResourceState::Undefined;
	FrameGraphPhysicalResource Access = {};

	// Set for resources from the pool, which carry their state from frame to frame.
	PooledResource* Pooled = nullptr;
	// Keeps the pool from handing the resource out again; a transient lets go after its last pass, so a later one can reuse it.
	PooledResourceRef PoolReference;
	// Where the pooled texture goes when the frame has executed, for whoever needs it next frame.
	PooledResourceRef* ExtractionTarget = nullptr;

	bool RestoresInitialState() const noexcept
	{
		const bool bRestoresInitialState = bExternal && Pooled == nullptr;
		return bRestoresInitialState;
	}
};
