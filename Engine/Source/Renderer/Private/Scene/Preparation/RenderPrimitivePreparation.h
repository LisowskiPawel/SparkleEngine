// A scene primitive resolved for one frame, with the bounds views cull against.
#pragma once

#include "Scene/MeshDraw.h"
#include "GameFramework/Public/Rendering/RenderObjectId.h"
#include "Assets/Public/Scene/Materials/AlphaMode.h"
#include "Scene/Preparation/RenderMeshWorldBounds.h"

#include <span>

struct PreparedRenderPrimitive final
{
	RenderObjectId Object;
	MeshDraw Draw;
	RenderMeshWorldBounds WorldBounds;
	AlphaMode MaterialAlphaMode = AlphaMode::Opaque;
};

void PrepareRenderPrimitiveBounds(std::span<PreparedRenderPrimitive> primitives) noexcept;
