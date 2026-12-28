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
	const auto resolvedAttachmentName = name ? name : "";
	return resolvedAttachmentName;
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
	const bool bInvalidCamera = bInvalidPerspective || !std::isfinite(perspective.zfar);
	if (bInvalidCamera)
	{
		const std::string message = std::format("glTF camera {} uses an unsupported projection or perspective parameters.", nodeIndex);
		throw Diagnostics::Error(message);
	}

	const auto name = ResolveAttachmentName(node.name, node.camera->name);
	CameraDesc resolvedCamera = {.Name = std::string(name), .FovYDegrees = DirectX::XMConvertToDegrees(perspective.yfov), .NearZ = perspective.znear, .FarZ = perspective.zfar};
	return resolvedCamera;
}

static SceneLightPayload BuildLightPayload(const cgltf_light& source, const DirectX::XMFLOAT3& worldDirection, std::uint32_t nodeIndex)
{
	switch (source.type)
	{
		case cgltf_light_type_directional:
		{
			auto lightPayload = DirectionalLightDesc{.WorldDirection = worldDirection, .Illuminance = source.intensity};
			return lightPayload;
		}

		case cgltf_light_type_point:
		{
			auto lightPayload = PointLightDesc{.Intensity = source.intensity, .AttenuationRange = source.range};
			return lightPayload;
		}

		case cgltf_light_type_spot:
		{
			auto lightPayload = SpotLightDesc{
				.WorldDirection = worldDirection,
				.Intensity = source.intensity,
				.AttenuationRange = source.range,
				.InnerAngleRadians = source.spot_inner_cone_angle,
				.OuterAngleRadians = source.spot_outer_cone_angle};
			return lightPayload;
		}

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
	DirectX::XMFLOAT3 worldDirection;
	const auto forwardVector = DirectX::XMLoadFloat3(&WorldCoordinates::kForward);
	const auto worldForward = DirectX::XMVector3TransformNormal(forwardVector, worldTransform);
	const auto unitWorldForward = DirectX::XMVector3Normalize(worldForward);
	DirectX::XMStoreFloat3(&worldDirection, unitWorldForward);

	SceneLightDesc light;
	light.Common.Name = ResolveAttachmentName(node.name, source.name);
	light.Common.Color = DirectX::XMFLOAT3(source.color);
	DirectX::XMStoreFloat4x4(&light.Common.WorldTransform, worldTransform);
	light.Payload = BuildLightPayload(source, worldDirection, nodeIndex);
	return light;
}

void ImportGltfSceneAttachments(const cgltf_data& data, ImportedScene& scene)
{
	for (const cgltf_node& node : std::span(data.nodes, data.nodes_count))
	{
		const bool bIsInDisplayedScene = IsInDisplayedScene(data, node);
		if (!bIsInDisplayedScene)
		{
			continue;
		}

		const auto sourceNodeIndex = cgltf_node_index(&data, &node);
		const auto nodeIndex = static_cast<std::uint32_t>(sourceNodeIndex);
		const auto worldTransform = DirectX::XMMatrixRotationY(DirectX::XM_PI) * GltfCoordinateConverter::ComputeNodeWorldTransform(node);

		const bool bHasCamera = static_cast<bool>(node.camera);
		if (bHasCamera)
		{
			auto camera = ReadCamera(node, nodeIndex);
			scene.AppendCamera(std::move(camera), worldTransform);
		}

		const bool bHasLight = static_cast<bool>(node.light);
		if (bHasLight)
		{
			auto light = ReadLight(node, nodeIndex, worldTransform);
			scene.Lights.push_back(std::move(light));
		}
	}
}
