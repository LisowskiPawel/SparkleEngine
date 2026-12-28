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
				return {"Directional Light", EditorGlyphs::DirectionalLight};
			case SceneLightKind::Point:
				return {"Point Light", EditorGlyphs::PointLight};
			case SceneLightKind::Spot:
				return {"Spot Light", EditorGlyphs::SpotLight};
			case SceneLightKind::Rect:
				return {"Rect Light", EditorGlyphs::RectLight};
			default:
				return {"Light", EditorGlyphs::Light};
		}
	}

	static std::string ResolveLabel(const std::string& authoredName, const char* typeLabel, std::size_t index)
	{
		return authoredName.empty() ? std::string(typeLabel) + " " + std::to_string(index + 1) : authoredName;
	}

	Entry BuildEntry(const WorldCameraReadData& camera, std::size_t index)
	{
		return {ResolveLabel(camera.Description.name, "Camera", index), "Camera", {SceneObjectType::Camera, camera.Entity}, camera.bVisible, EditorGlyphs::Camera};
	}

	Entry BuildEntry(const WorldLightReadData& light, std::size_t index)
	{
		const auto [typeLabel, icon] = DescribeLight(light.Description.GetKind());
		const SceneLightCommonDesc& common = light.Description.common;
		return {ResolveLabel(common.name, typeLabel, index), typeLabel, {SceneObjectType::Light, light.Entity}, common.bVisible, icon};
	}

	Entry BuildEntry(const WorldMeshReadData& mesh, std::size_t index)
	{
		const bool bSkeletal = mesh.Kind == SceneMeshKind::Skeletal;
		const char* typeLabel = bSkeletal ? "Skeletal Mesh" : "Static Mesh";
		const char* icon = bSkeletal ? EditorGlyphs::SkinnedMesh : EditorGlyphs::StaticMesh;
		return {ResolveLabel({}, "Mesh", index), typeLabel, {SceneObjectType::Mesh, mesh.Entity}, mesh.bVisible, icon};
	}

	Entry BuildEntry(const std::optional<SceneSkyDesc>& sky)
	{
		return {sky ? "Sky" : "Sky (Engine Default)", "Sky", {SceneObjectType::Sky, EntityId{}}, !sky || sky->bEnabled, EditorGlyphs::Sky};
	}
}
