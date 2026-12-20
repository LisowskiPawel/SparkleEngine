#include "Gltf/GltfSceneAttachments.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Math/WorldCoordinateSystem.h"
#include "Gltf/GltfCoordinateConverter.h"
#include "Types/ImportedScene.h"
#include "Types/ImportedSceneName.h"

#include <cgltf.h>

#include <cmath>
#include <format>

static Assets::CookedSceneCameraRecord ReadCamera(const cgltf_node& node, std::uint32_t nodeIndex, DirectX::FXMMATRIX worldTransform)
{
	Assets::CookedSceneCameraRecord camera;
	camera.projectionKind = Assets::CookedSceneCameraProjectionKind::Perspective;
	camera.sourceNodeIndex = static_cast<std::uint32_t>(nodeIndex);

	const cgltf_camera& sourceCamera = *node.camera;
	if (sourceCamera.type != cgltf_camera_type_perspective)
	{
		throw Diagnostics::Error(std::format("glTF camera {} uses an unsupported projection.", nodeIndex));
	}

	const cgltf_camera_perspective& perspective = sourceCamera.data.perspective;
	// The renderer derives aspect ratio from the current viewport. A source aspect ratio is therefore intentionally
	// discarded, while the vertical field of view and finite clip range remain authoritative camera data.
	const bool bFovFinite = std::isfinite(perspective.yfov);
	const bool bClipPlanesFinite = std::isfinite(perspective.znear) && std::isfinite(perspective.zfar);
	const bool bProjectionFinite = bFovFinite && bClipPlanesFinite;
	const bool bPositiveNearRange = perspective.yfov > 0.0f && perspective.znear > 0.0f;
	const bool bClipPlanesOrdered = bPositiveNearRange && perspective.zfar > perspective.znear;
	if (!perspective.has_zfar || !bProjectionFinite || !bClipPlanesOrdered)
	{
		throw Diagnostics::Error(std::format("glTF camera {} uses unsupported perspective parameters.", nodeIndex));
	}
	if (perspective.has_aspect_ratio)
	{
		const bool bAspectValid = std::isfinite(perspective.aspect_ratio) && perspective.aspect_ratio > 0.0f;
		if (!bAspectValid)
		{
			throw Diagnostics::Error(std::format("glTF camera {} uses unsupported perspective parameters.", nodeIndex));
		}
	}

	camera.fovYRadians = perspective.yfov;
	camera.nearZ = perspective.znear;
	camera.farZ = perspective.zfar;
	const auto name = ResolveImportedSceneName(node.name, sourceCamera.name);
	WriteImportedSceneName(camera.name, name, "glTF camera", nodeIndex);
	DirectX::XMStoreFloat4x4(&camera.worldTransform, worldTransform);
	return camera;
}

static SceneLightKind ReadLightKind(cgltf_light_type lightType) noexcept
{
	switch (lightType)
	{
		case cgltf_light_type_directional:
			return SceneLightKind::Directional;
		case cgltf_light_type_point:
			return SceneLightKind::Point;
		case cgltf_light_type_spot:
			return SceneLightKind::Spot;
		default:
			return SceneLightKind::Unknown;
	}
}

static Assets::CookedSceneLightRecord ReadLight(const cgltf_node& node, std::uint32_t nodeIndex, DirectX::FXMMATRIX worldTransform)
{
	const cgltf_light& sourceLight = *node.light;

	Assets::CookedSceneLightRecord light;
	light.kind = ReadLightKind(sourceLight.type);
	if (light.kind == SceneLightKind::Unknown)
	{
		throw Diagnostics::Error(std::format("glTF light {} uses an unsupported light kind.", nodeIndex));
	}
	light.color = {sourceLight.color[0], sourceLight.color[1], sourceLight.color[2]};
	if (light.kind == SceneLightKind::Directional)
	{
		light.illuminance = sourceLight.intensity;
	}
	else
	{
		light.luminousIntensity = sourceLight.intensity;
	}
	light.range = sourceLight.range;
	light.innerAngleRadians = sourceLight.spot_inner_cone_angle;
	light.outerAngleRadians = sourceLight.spot_outer_cone_angle;
	light.sourceNodeIndex = static_cast<std::uint32_t>(nodeIndex);
	light.direction = GltfCoordinateConverter::TransformDirection(worldTransform, {WorldCoordinates::kForwardX, WorldCoordinates::kForwardY, WorldCoordinates::kForwardZ});
	DirectX::XMStoreFloat4x4(&light.worldTransform, worldTransform);
	const auto name = ResolveImportedSceneName(node.name, sourceLight.name);
	WriteImportedSceneName(light.name, name, "glTF light", nodeIndex);
	light.flags = Assets::kCookedSceneLightVisible;
	return light;
}

void ImportGltfSceneAttachments(const cgltf_data& data, ImportedScene& scene)
{
	scene.cameras.reserve(data.cameras_count);
	scene.lights.reserve(data.lights_count);
	for (cgltf_size nodeIndex = 0; nodeIndex < data.nodes_count; ++nodeIndex)
	{
		const auto& node = data.nodes[nodeIndex];
		if (!node.camera && !node.light)
		{
			continue;
		}

		const auto sourceIndex = static_cast<std::uint32_t>(nodeIndex);
		const auto worldTransform = GltfCoordinateConverter::ComputeCameraOrLightWorldTransform(node);
		if (node.camera)
		{
			scene.cameras.push_back(ReadCamera(node, sourceIndex, worldTransform));
		}
		if (node.light)
		{
			scene.lights.push_back(ReadLight(node, sourceIndex, worldTransform));
		}
	}
}
