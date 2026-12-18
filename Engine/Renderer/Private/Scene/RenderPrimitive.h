#pragma once

#include "Meshes/GpuMeshHandle.h"
#include "Rendering/RenderSceneDelta.h"
#include "Rendering/RenderSceneDynamicData.h"

#include <cstdint>

struct RenderPrimitive final
{
	RenderObjectId Object;
	RenderObjectStaticData Static;
	RenderObjectDynamicData Dynamic;
	GpuMeshHandle GpuMesh;
	std::uint32_t GpuSceneSlot = 0;
	bool bGpuMeshResident = false;
};
