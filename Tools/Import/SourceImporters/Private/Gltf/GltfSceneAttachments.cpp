#include "Gltf/GltfSceneAttachments.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Math/WorldCoordinateSystem.h"
#include "Gltf/GltfCoordinateConverter.h"
#include "SourceImporters/Public/Types/ImportedScene.h"
#include "Types/ImportedSceneName.h"

#include <cgltf.h>

#include <cmath>
#include <format>
#include <span>

static std::string_view ResolveAttachmentName(const char* nodeName, const char* attachmentName) noexcept
{
	const char* name = nodeName && *nodeName ? nodeName : attachmentName;
	return name ? name : "";
}

static Assets::CookedSceneCameraRecord ReadCamera(const cgltf_node& node, std::uint32_t nodeIndex, DirectX::FXMMATRIX worldTransform)
{
	// The renderer derives aspect ratio from the current viewport. The authored aspect ratio is discarded.
	const cgltf_camera_perspective& perspective = node.camera->data.perspective;
	const bool bFinitePerspective = node.camera->type == cgltf_camera_type_perspective && perspective.has_zfar;
	const bool bValidFov = perspective.yfov > 0.0f && std::isfinite(perspective.yfov);
	const bool bValidClipRange = perspective.znear > 0.0f && perspective.zfar > perspective.znear;
	const bool bValidProjection = bValidFov && bValidClipRange;
	if (!bFinitePerspective || !bValidProjection || !std::isfinite(perspective.zfar))
	{
		throw Diagnostics::Error(std::format("glTF camera {} uses an unsupported projection or perspective parameters.", nodeIndex));
	}

	Assets::CookedSceneCameraRecord camera;
	camera.projectionKind = Assets::CookedSceneCameraProjectionKind::Perspective;
	camera.sourceNodeIndex = nodeIndex;
	camera.fovYRadians = perspective.yfov;
	camera.nearZ = perspective.znear;
	camera.farZ = perspective.zfar;
	const auto attachmentName = ResolveAttachmentName(node.name, node.camera->name);
	WriteImportedSceneName(camera.name, attachmentName, "glTF camera", nodeIndex);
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
			// The cooked manifest rejects unknown light kinds.
			return SceneLightKind::Unknown;
	}
}

static Assets::CookedSceneLightRecord ReadLight(const cgltf_node& node, std::uint32_t nodeIndex, DirectX::FXMMATRIX worldTransform)
{
	const cgltf_light& source = *node.light;
	Assets::CookedSceneLightRecord light;
	light.kind = ReadLightKind(source.type);
	light.color = DirectX::XMFLOAT3(source.color);
	(light.kind == SceneLightKind::Directional ? light.illuminance : light.luminousIntensity) = source.intensity;
	light.range = source.range;
	light.innerAngleRadians = source.spot_inner_cone_angle;
	light.outerAngleRadians = source.spot_outer_cone_angle;
	light.sourceNodeIndex = nodeIndex;
	light.flags = Assets::kCookedSceneLightVisible;
	const auto forward = DirectX::XMLoadFloat3(&WorldCoordinates::kForward);
	DirectX::XMStoreFloat3(&light.direction, DirectX::XMVector3Normalize(DirectX::XMVector3TransformNormal(forward, worldTransform)));
	DirectX::XMStoreFloat4x4(&light.worldTransform, worldTransform);
	const auto attachmentName = ResolveAttachmentName(node.name, source.name);
	WriteImportedSceneName(light.name, attachmentName, "glTF light", nodeIndex);
	return light;
}

void ImportGltfSceneAttachments(const cgltf_data& data, ImportedScene& scene)
{
	for (const cgltf_node& node : std::span(data.nodes, data.nodes_count))
	{
		const auto nodeIndex = static_cast<std::uint32_t>(cgltf_node_index(&data, &node));
		const auto worldTransform = DirectX::XMMatrixRotationY(DirectX::XM_PI) * GltfCoordinateConverter::ComputeNodeWorldTransform(node);
		if (node.camera)
		{
			scene.cameras.push_back(ReadCamera(node, nodeIndex, worldTransform));
		}
		if (node.light)
		{
			scene.lights.push_back(ReadLight(node, nodeIndex, worldTransform));
		}
	}
}
