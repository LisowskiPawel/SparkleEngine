// Imports the cameras and lights attached to glTF scene nodes.

#include "Gltf/GltfImporter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Math/WorldCoordinateSystem.h"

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
	const bool bInvalidPerspective = !bFinitePerspective || !bValidProjection;
	if (bInvalidPerspective || !std::isfinite(perspective.zfar))
	{
		const std::string message = std::format("glTF camera {} uses an unsupported projection or perspective parameters.", nodeIndex);
		throw Diagnostics::Error(message);
	}

	const auto name = ResolveAttachmentName(node.name, node.camera->name);
	return {.Name = std::string(name), .FovYDegrees = DirectX::XMConvertToDegrees(perspective.yfov), .NearZ = perspective.znear, .FarZ = perspective.zfar};
}

static SceneLightPayload BuildLightPayload(const cgltf_light& source, const DirectX::XMFLOAT3& direction, std::uint32_t nodeIndex)
{
	switch (source.type)
	{
		case cgltf_light_type_directional:
			return DirectionalLightDesc{.Direction = direction, .Illuminance = source.intensity};
		case cgltf_light_type_point:
			return PointLightDesc{.Intensity = source.intensity, .AttenuationRange = source.range};
		case cgltf_light_type_spot:
			return SpotLightDesc{
				.Direction = direction,
				.Intensity = source.intensity,
				.AttenuationRange = source.range,
				.InnerAngleRadians = source.spot_inner_cone_angle,
				.OuterAngleRadians = source.spot_outer_cone_angle};
		default:
		{
			const std::string message = std::format("glTF light {} has an unsupported kind.", nodeIndex);
			throw Diagnostics::Error(message);
		}
	}
}

static SceneLightDesc ReadLight(const cgltf_node& node, std::uint32_t nodeIndex, DirectX::FXMMATRIX worldTransform)
{
	const cgltf_light& source = *node.light;
	DirectX::XMFLOAT3 direction;
	const auto forwardVector = DirectX::XMLoadFloat3(&WorldCoordinates::kForward);
	const auto worldForward = DirectX::XMVector3TransformNormal(forwardVector, worldTransform);
	const auto normalizedVector = DirectX::XMVector3Normalize(worldForward);
	DirectX::XMStoreFloat3(&direction, normalizedVector);

	SceneLightDesc light;
	light.Common.Name = ResolveAttachmentName(node.name, source.name);
	light.Common.Color = DirectX::XMFLOAT3(source.color);
	DirectX::XMStoreFloat4x4(&light.Common.WorldTransform, worldTransform);
	light.Payload = BuildLightPayload(source, direction, nodeIndex);
	return light;
}

void ImportGltfSceneAttachments(const cgltf_data& data, ImportedScene& scene)
{
	for (const cgltf_node& node : std::span(data.nodes, data.nodes_count))
	{
		if (!IsInDisplayedScene(data, node))
		{
			continue;
		}
		const auto sourceNodeIndex = cgltf_node_index(&data, &node);
		const auto nodeIndex = static_cast<std::uint32_t>(sourceNodeIndex);
		const auto worldTransform = DirectX::XMMatrixRotationY(DirectX::XM_PI) * GltfCoordinateConverter::ComputeNodeWorldTransform(node);
		if (node.camera)
		{
			auto camera = ReadCamera(node, nodeIndex);
			scene.AppendCamera(std::move(camera), worldTransform);
		}
		if (node.light)
		{
			auto light = ReadLight(node, nodeIndex, worldTransform);
			scene.Lights.push_back(std::move(light));
		}
	}
}
