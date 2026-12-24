#pragma once

#include "RHI/Public/RayTracing/RhiRayTracingDesc.h"

#include <DirectXMath.h>

#include <cstdint>
#include <vector>

class GpuMesh;
struct MeshDraw;
struct PreparedRenderScene;
struct VertexSkinInfluence;

bool AreRayTracingBlasGeometriesEqual(const RhiRayTracingGeometryDesc& left, const RhiRayTracingGeometryDesc& right) noexcept;
void ComputeRayTracingSkinnedPositions(const PreparedRenderScene& preparedScene, const MeshDraw& draw, const GpuMesh& mesh, std::vector<DirectX::XMFLOAT3>& outPositions) noexcept;
