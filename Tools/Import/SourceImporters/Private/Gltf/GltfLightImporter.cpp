#include "Gltf/GltfLightImporter.h"

#include "Gltf/GltfCoordinateConverter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Math/WorldCoordinateSystem.h"
#include "Types/ImportedSceneName.h"

#include <cgltf.h>

#include <DirectXMath.h>

#include <format>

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

void GltfLightImporter::ImportLights(const cgltf_data& data, ImportedScene& importedScene)
{
	importedScene.lights.reserve(data.lights_count);
	for (cgltf_size nodeIndex = 0; nodeIndex < data.nodes_count; ++nodeIndex)
	{
		const cgltf_node& node = data.nodes[nodeIndex];
		if (node.light == nullptr)
		{
			continue;
		}

		const cgltf_light& sourceLight = *node.light;
		const DirectX::XMMATRIX worldTransform = GltfCoordinateConverter::ComputeCameraOrLightWorldTransform(node);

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
		importedScene.lights.push_back(light);
	}
}
