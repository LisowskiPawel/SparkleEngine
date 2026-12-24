#pragma once

#include "Scene/MeshDraw.h"
#include "GameFramework/Public/Rendering/RenderObjectId.h"
#include "Scene/Materials/MaterialData.h"
#include "Scene/Preparation/RenderMeshWorldBounds.h"

#include <span>

struct PreparedRenderPrimitive final
{
	RenderObjectId Object;
	MeshDraw Draw;
	RenderMeshWorldBounds WorldBounds;
	MaterialGpuHandle Material;
	AlphaMode MaterialAlphaMode = AlphaMode::Opaque;
};

void PrepareRenderPrimitiveBounds(std::span<PreparedRenderPrimitive> primitives) noexcept;
