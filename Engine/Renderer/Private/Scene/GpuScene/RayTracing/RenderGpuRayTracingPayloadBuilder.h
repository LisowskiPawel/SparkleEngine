#pragma once

#include "Scene/GpuScene/RenderGpuScenePayloads.h"

class GpuMeshCache;
struct PreparedRenderScene;

RenderGpuRayTracingPayloads BuildRenderGpuRayTracingPayloads(const PreparedRenderScene& preparedScene, const GpuMeshCache& meshes);
