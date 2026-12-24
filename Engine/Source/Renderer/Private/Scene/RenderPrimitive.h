#pragma once

#include "Meshes/GpuMeshHandle.h"
#include "GameFramework/Public/Rendering/RenderSceneDelta.h"
#include "GameFramework/Public/Rendering/RenderSceneDynamicData.h"

struct RenderPrimitive final
{
	RenderObjectId Object;
	RenderObjectStaticData Static;
	RenderObjectDynamicData Dynamic;
	GpuMeshHandle GpuMesh;
	bool bGpuMeshResident = false;
};
