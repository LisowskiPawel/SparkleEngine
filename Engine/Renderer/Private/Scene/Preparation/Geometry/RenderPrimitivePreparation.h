#pragma once

#include "Scene/Meshes/MeshInstanceGroup.h"

#include "Scene/Geometry/MeshDraw.h"
#include "Rendering/RenderObjectId.h"
#include "Scene/Materials/MaterialData.h"
#include "Scene/Preparation/Geometry/RenderMeshWorldBounds.h"

#include <DirectXMath.h>

#include <cstdint>
#include <span>

struct PreparedRenderPrimitive final
{
	RenderObjectId Object;
	MeshDraw Draw;
	RenderMeshWorldBounds WorldBounds;
	MaterialGpuHandle Material;
	SceneMeshInstanceGroupIndex InstanceGroupIndex = kInvalidSceneMeshInstanceGroupIndex;
	std::uint32_t MaterialAlphaMode = 0u;
};

void PrepareRenderPrimitiveBounds(std::span<PreparedRenderPrimitive> primitives) noexcept;
