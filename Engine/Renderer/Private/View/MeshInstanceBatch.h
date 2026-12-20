#pragma once

#include "Meshes/GpuMeshHandle.h"
#include "Assets/Public/Scene/Meshes/SceneMeshKind.h"

#include <cstdint>

enum class RenderMaterialClassification : std::uint8_t
{
	Opaque,
	AlphaTested,
	Transparent,
	Rejected
};

struct MeshInstanceBatch final
{
	GpuMeshHandle Mesh;
	std::uint32_t materialSlot = 0;
	std::uint32_t firstInstance = 0;
	std::uint32_t instanceCount = 0;
	SceneMeshKind meshKind = SceneMeshKind::Static;
	RenderMaterialClassification materialClassification = RenderMaterialClassification::Rejected;
};
