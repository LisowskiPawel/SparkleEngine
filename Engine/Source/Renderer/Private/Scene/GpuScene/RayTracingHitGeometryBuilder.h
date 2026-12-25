#pragma once

#include "Scene/GpuScene/RayTracingHitGeometry.h"

class GpuMeshCache;
struct PreparedRenderScene;

RayTracingHitGeometry BuildRayTracingHitGeometry(const PreparedRenderScene& preparedScene, const GpuMeshCache& meshes);
