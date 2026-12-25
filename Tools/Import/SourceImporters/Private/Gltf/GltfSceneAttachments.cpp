// Imports the cameras and lights attached to glTF scene nodes.

#include "Gltf/GltfSceneAttachments.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Math/WorldCoordinateSystem.h"
#include "Gltf/GltfCoordinateConverter.h"
#include "SourceImporters/Public/Types/ImportedScene.h"

#include <cgltf.h>

#include <cmath>
#include <format>
#include <span>
#include <string>
#include <utility>

static std::string_view ResolveAttachmentName(const char* nodeName, const char* attachmentName) noexcept
{
	const char* name = nodeName && *nodeName ? nodeName : attachmentName;
	return name ? name : "";
}

static CameraDesc ReadCamera(const cgltf_node& node, std::uint32_t nodeIndex)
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

	const auto name = ResolveAttachmentName(node.name, node.camera->name);
	return {.name = std::string(name), .fovYDegrees = DirectX::XMConvertToDegrees(perspective.yfov), .nearZ = perspective.znear, .farZ = perspective.zfar};
}

static SceneLightPayload BuildLightPayload(const cgltf_light& source, const DirectX::XMFLOAT3& direction, std::uint32_t nodeIndex)
{
	switch (source.type)
	{
		case cgltf_light_type_directional:
			return SceneDirectionalLightDesc{.direction = direction, .illuminance = source.intensity};
		case cgltf_light_type_point:
			return PointLightDesc{.luminousIntensity = source.intensity, .attenuationRange = source.range};
		case cgltf_light_type_spot:
			return SpotLightDesc{
			    .direction = direction,
			    .luminousIntensity = source.intensity,
			    .attenuationRange = source.range,
			    .innerAngleRadians = source.spot_inner_cone_angle,
			    .outerAngleRadians = source.spot_outer_cone_angle};
		default:
			throw Diagnostics::Error(std::format("glTF light {} has an unsupported kind.", nodeIndex));
	}
}

static SceneLightDesc ReadLight(const cgltf_node& node, std::uint32_t nodeIndex, DirectX::FXMMATRIX worldTransform)
{
	const cgltf_light& source = *node.light;
	DirectX::XMFLOAT3 direction;
	const auto worldForward = DirectX::XMVector3TransformNormal(DirectX::XMLoadFloat3(&WorldCoordinates::kForward), worldTransform);
	DirectX::XMStoreFloat3(&direction, DirectX::XMVector3Normalize(worldForward));

	SceneLightDesc light;
	light.common.name = ResolveAttachmentName(node.name, source.name);
	light.common.color = DirectX::XMFLOAT3(source.color);
	DirectX::XMStoreFloat4x4(&light.common.worldTransform, worldTransform);
	light.payload = BuildLightPayload(source, direction, nodeIndex);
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
			auto camera = ReadCamera(node, nodeIndex);
			scene.AppendCamera(std::move(camera), worldTransform);
		}
		if (node.light)
		{
			auto light = ReadLight(node, nodeIndex, worldTransform);
			scene.lights.push_back(std::move(light));
		}
	}
}
