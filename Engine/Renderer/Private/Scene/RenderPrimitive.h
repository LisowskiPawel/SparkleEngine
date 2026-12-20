#pragma once

#include "Meshes/GpuMeshHandle.h"
#include "Rendering/RenderSceneDelta.h"
#include "Rendering/RenderSceneDynamicData.h"

struct RenderPrimitive final
{
	RenderObjectId Object;
	RenderObjectStaticData Static;
	RenderObjectDynamicData Dynamic;
	GpuMeshHandle GpuMesh;
	bool bGpuMeshResident = false;
};
