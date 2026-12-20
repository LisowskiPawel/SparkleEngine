#pragma once

#include "Scene/Meshes/MeshInstanceGroup.h"

#include "Scene/Geometry/MeshDraw.h"
#include "Rendering/RenderObjectId.h"
#include "Scene/Materials/MaterialData.h"
#include "Scene/Preparation/Geometry/RenderMeshWorldBounds.h"

#include <DirectXMath.h>

#include <cstdint>
#include <span>

struct ResolvedRenderPrimitive final
{
	RenderObjectId Object;
	MeshDraw Draw;
	DirectX::XMFLOAT4X4 WorldMatrix = {};
	DirectX::XMFLOAT4X4 PreviousWorldMatrix = {};
	DirectX::XMFLOAT3X4 WorldInverseTranspose = {};
	MaterialGpuHandle Material;
	SceneMeshInstanceGroupIndex InstanceGroupIndex = kInvalidSceneMeshInstanceGroupIndex;
	std::uint32_t MaterialAlphaMode = 0u;
};

struct PreparedRenderPrimitive final
{
	RenderObjectId Object;
	MeshDraw Draw;
	RenderMeshWorldBounds WorldBounds;
	MaterialGpuHandle Material;
	SceneMeshInstanceGroupIndex InstanceGroupIndex = kInvalidSceneMeshInstanceGroupIndex;
	std::uint32_t MaterialAlphaMode = 0u;
};

void PrepareRenderPrimitives(std::span<const ResolvedRenderPrimitive> inputs, std::span<PreparedRenderPrimitive> outputs) noexcept;
