// The scene as one frame renders it: the mesh instances, lights and sky it shows and the GPU buffers that hold them.

#pragma once

#include "Assets/Public/Scene/Meshes/Mesh.h"
#include "GameFramework/Public/Rendering/RenderObjectId.h"
#include "Meshes/GpuMeshHandle.h"
#include "Scene/GpuScene/GpuSceneBuffers.h"
#include "Scene/Materials/GpuMaterialTable.h"
#include "ShaderData/LightGpuData.h"
#include "ShaderData/MeshInstanceShaderData.h"

#include <DirectXMath.h>

#include <cstdint>
#include <memory>
#include <vector>

struct GpuTexture;

struct MeshInstance final
{
	RenderObjectId Object;
	GpuMeshHandle Mesh;
	SceneMeshKind MeshKind = SceneMeshKind::Static;
	std::uint32_t MaterialSlot = 0;
	std::uint64_t SkeletonAssetId = 0;
	std::uint32_t JointMatrixOffset = kInvalidMeshInstanceJointMatrixOffset;
	DirectX::XMFLOAT4X4 ObjectToWorldMatrix = {};
	DirectX::XMFLOAT4X4 PreviousObjectToWorldMatrix = {};
	DirectX::XMFLOAT3 LocalBoundsMin = {};
	DirectX::XMFLOAT3 LocalBoundsMax = {};

	// A negative scale turns the winding of the rasterized triangles around (glTF 2.0, section 3.7.4).
	bool bMirrored = false;
};

struct RenderSkyImage final
{
	const GpuTexture* Texture = nullptr;
	float Luminance = 1.0f;
	float RotationRadians = 0.0f;
};

struct RenderSky final
{
	RenderSkyImage Image;
	RenderSkyImage SecondImage;
	DirectX::XMFLOAT3 Color{1.0f, 1.0f, 1.0f};
	float RotationRadians = 0.0f;
	float PreviousRotationRadians = 0.0f;
	bool bEnabled = true;
};

struct RenderSceneFrame final
{
	// Ordered by ascending object slot.
	std::vector<MeshInstance> MeshInstances;
	std::vector<DirectX::XMFLOAT4X4> JointMatrices;
	std::vector<DirectX::XMFLOAT4X4> PreviousJointMatrices;
	std::vector<DirectionalLightGpuData> DirectionalLights;
	std::vector<PointLightGpuData> PointLights;
	std::vector<SpotLightGpuData> SpotLights;
	std::vector<RectLightGpuData> RectLights;

	// The object behind every light row, grouped as the rows are: directional, point, spot, rect.
	std::vector<RenderObjectId> LightObjects;
	RenderSky Sky;

	// Shared so the materials outlive a scene change while this frame is still in flight.
	std::shared_ptr<const GpuMaterialTable> MaterialTable;
	GpuSceneBuffers GpuBuffers;
};
