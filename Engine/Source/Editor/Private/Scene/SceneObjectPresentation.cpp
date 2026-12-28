// How a scene object is named and symbolised wherever the editor lists it.

#include "Scene/SceneObjectPresentation.h"

#include "Icons/EditorGlyphs.h"
#include "GameFramework/Public/World/WorldReadView.h"

#include <utility>

namespace SceneObjectPresentation
{
	// Returns the kind's type label and its glyph.
	static std::pair<const char*, const char*> DescribeLight(SceneLightKind kind) noexcept
	{
		switch (kind)
		{
			case SceneLightKind::Directional:
			{
				std::pair<const char*, const char*> describeLight = {"Directional Light", EditorGlyphs::DirectionalLight};
				return describeLight;
			}

			case SceneLightKind::Point:
			{
				std::pair<const char*, const char*> describeLight = {"Point Light", EditorGlyphs::PointLight};
				return describeLight;
			}

			case SceneLightKind::Spot:
			{
				std::pair<const char*, const char*> describeLight = {"Spot Light", EditorGlyphs::SpotLight};
				return describeLight;
			}

			case SceneLightKind::Rect:
			{
				std::pair<const char*, const char*> describeLight = {"Rect Light", EditorGlyphs::RectLight};
				return describeLight;
			}

			default:
			{
				std::pair<const char*, const char*> describeLight = {"Light", EditorGlyphs::Light};
				return describeLight;
			}
		}
	}

	static std::string ResolveLabel(const std::string& authoredName, const char* typeLabel, std::size_t index)
	{
		const auto label = authoredName.empty() ? std::string(typeLabel) + " " + std::to_string(index + 1) : authoredName;
		return label;
	}

	Entry BuildEntry(const WorldCameraReadData& camera, std::size_t index)
	{
		Entry entry = {ResolveLabel(camera.Description.Name, "Camera", index), "Camera", {SceneObjectType::Camera, camera.Entity}, camera.bVisible, EditorGlyphs::Camera};
		return entry;
	}

	Entry BuildEntry(const WorldLightReadData& light, std::size_t index)
	{
		const auto kind = light.Description.GetKind();
		const auto [typeLabel, icon] = DescribeLight(kind);
		const SceneLightCommonDesc& common = light.Description.Common;
		Entry entry = {ResolveLabel(common.Name, typeLabel, index), typeLabel, {SceneObjectType::Light, light.Entity}, common.bVisible, icon};
		return entry;
	}

	Entry BuildEntry(const WorldMeshReadData& mesh, std::size_t index)
	{
		const bool bSkeletal = mesh.Kind == SceneMeshKind::Skeletal;
		const char* typeLabel = bSkeletal ? "Skeletal Mesh" : "Static Mesh";
		const char* icon = bSkeletal ? EditorGlyphs::SkinnedMesh : EditorGlyphs::StaticMesh;
		Entry entry = {ResolveLabel({}, "Mesh", index), typeLabel, {SceneObjectType::Mesh, mesh.Entity}, mesh.bVisible, icon};
		return entry;
	}

	Entry BuildEntry(const std::optional<SceneSkyDesc>& sky)
	{
		Entry entry = {sky ? "Sky" : "Sky (Engine Default)", "Sky", {SceneObjectType::Sky, EntityId{}}, !sky || sky->bEnabled, EditorGlyphs::Sky};
		return entry;
	}
}
