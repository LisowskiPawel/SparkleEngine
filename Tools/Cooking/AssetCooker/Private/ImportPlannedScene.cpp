// Imports a planned scene and gives its materials the values their publisher states outside the scene file.

#include "ImportPlannedScene.h"

#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "SourceImporters/Public/SourceSceneImporter.h"

#include <nlohmann/json.hpp>

#include <array>
#include <format>
#include <string_view>

static void SetMaterialValue(ImportedMaterial& material, std::string_view key, const nlohmann::json& value)
{
	MaterialProperties& properties = material.properties;
	if (key == "baseColor")
	{
		const auto [red, green, blue] = value.get<std::array<float, 3>>();
		properties.baseColor = {red, green, blue, properties.baseColor.w};
	}
	else if (key == "opacity")
	{
		properties.alphaMode = AlphaMode::Blend;
		properties.baseColor.w = value.get<float>();
	}
	else if (key == "metallic")
	{
		properties.metallic = value.get<float>();
	}
	else if (key == "roughness")
	{
		properties.roughness = value.get<float>();
	}
	else if (key == "ior")
	{
		const float ior = value.get<float>();
		properties.f0 = ReflectanceFromIor(ior);
	}
	else if (key == "transmission")
	{
		properties.transmission = value.get<float>();
	}
	else if (key == "diffuseTransmission")
	{
		properties.diffuseTransmission = value.get<float>();
	}
	else if (key == "thinWalled")
	{
		properties.bThinWalled = value.get<bool>();
	}
	else if (key == "attenuationColor")
	{
		const auto [red, green, blue] = value.get<std::array<float, 3>>();
		properties.attenuationColor = {red, green, blue};
	}
	else if (key == "attenuationDistance")
	{
		properties.attenuationDistance = value.get<float>();
	}
	else if (key == "nestedPriority")
	{
		properties.nestedPriority = value.get<std::uint32_t>();
		if (properties.nestedPriority > 14u)
		{
			throw Diagnostics::Error("nestedPriority can be 14 at most");
		}
	}
	else if (key == "emissiveColor")
	{
		const auto [red, green, blue] = value.get<std::array<float, 3>>();
		properties.emissiveColor = {red, green, blue};
	}
	else if (key == "emissiveStrength")
	{
		const float strength = value.get<float>();
		const DirectX::XMFLOAT3 emission = properties.emissiveColor;
		properties.emissiveColor = {emission.x * strength, emission.y * strength, emission.z * strength};
	}
	else if (key == "doubleSided")
	{
		properties.bDoubleSided = value.get<bool>();
	}
	else if (key == "textures")
	{
		if (!value.is_null())
		{
			throw Diagnostics::Error("'textures' can only be null, which removes them");
		}
		material.textureSources.clear();
	}
	else
	{
		throw Diagnostics::Error(std::format("unknown value '{}'", key));
	}
}

static void OverrideMaterial(ImportedScene& scene, std::string_view name, const nlohmann::json& values)
{
	bool bFound = false;
	for (ImportedMaterial& material : scene.materials)
	{
		if (material.name != name)
		{
			continue;
		}
		bFound = true;
		for (const auto& [key, value] : values.items())
		{
			SetMaterialValue(material, key, value);
		}
	}
	if (!bFound)
	{
		throw Diagnostics::Error(std::format("the scene has no material '{}'", name));
	}
}

static void RemoveVertexColors(ImportedScene& scene)
{
	for (ImportedMeshPrimitive& primitive : scene.meshPrimitives)
	{
		for (VertexData& vertex : primitive.geometry.vertices)
		{
			vertex.color = {1.0f, 1.0f, 1.0f, 1.0f};
		}
	}
}

static void ApplyMaterialOverrides(const std::filesystem::path& overridesPath, const std::filesystem::path& scenePath, ImportedScene& scene)
{
	const std::wstring sceneKey = Paths::MakePathKey(scenePath);
	const std::string text = Files::ReadFileText(overridesPath);
	const nlohmann::json overrides = nlohmann::json::parse(text);
	for (const nlohmann::json& entry : overrides)
	{
		const std::filesystem::path path = Filesystem::GetProjectPath() / entry.at("scene").get<std::string>();
		if (Paths::MakePathKey(path) != sceneKey)
		{
			continue;
		}
		if (entry.value("ignoreVertexColors", false))
		{
			RemoveVertexColors(scene);
		}
		for (const auto& [name, values] : entry.at("materials").items())
		{
			OverrideMaterial(scene, name, values);
		}
	}
}

ImportedScene ImportPlannedScene(const SceneCookEntry& entry)
{
	ImportedScene scene = ImportSourceScene(entry.sourcePath, entry.requiredAnimation);
	const std::filesystem::path overridesPath = Filesystem::GetProjectPath() / "MaterialOverrides.json";
	try
	{
		ApplyMaterialOverrides(overridesPath, entry.sourcePath, scene);
	}
	catch (const std::exception& error)
	{
		throw Diagnostics::Error(std::format("Material overrides '{}': {}", Strings::ToNarrow(overridesPath.native()), error.what()));
	}
	scene.sourceFiles.push_back(overridesPath);
	return scene;
}
