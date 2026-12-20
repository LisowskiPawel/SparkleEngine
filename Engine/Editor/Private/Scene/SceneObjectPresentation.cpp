#include "Scene/SceneObjectPresentation.h"

#include "Icons/EditorGlyphs.h"
#include "World/WorldReadView.h"

namespace SceneObjectPresentation
{
	struct LightPresentation final
	{
		const char* Label;
		const char* Icon;
	};

	static LightPresentation DescribeLight(SceneLightKind kind) noexcept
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

	std::string_view Entry::GetLabel() const noexcept
	{
		return std::visit([](const auto& label) -> std::string_view { return label; }, Label);
	}

	Entry BuildEntry(const WorldCameraReadData& camera, std::size_t index)
	{
		Entry entry{std::string_view(camera.Name), "Camera", {SceneObjectType::Camera, camera.Entity}, camera.bVisible, EditorGlyphs::Camera};
		if (camera.Name.empty())
		{
			entry.Label = "Camera " + std::to_string(index + 1);
		}
		return entry;
	}

	Entry BuildEntry(const WorldLightReadData& light, std::size_t index)
	{
		const LightPresentation presentation = DescribeLight(light.Description.GetKind());
		Entry entry{std::string_view(light.Description.common.name), presentation.Label, {SceneObjectType::Light, light.Entity}, light.Description.common.bVisible, presentation.Icon};
		if (light.Description.common.name.empty())
		{
			entry.Label = std::string(presentation.Label) + " " + std::to_string(index + 1);
		}
		return entry;
	}

	Entry BuildEntry(const WorldMeshReadData& mesh, std::size_t index)
	{
		const char* typeLabel = mesh.Kind == SceneMeshKind::Skeletal ? "Skeletal Mesh" : "Static Mesh";
		const auto icon = mesh.Kind == SceneMeshKind::Skeletal ? EditorGlyphs::SkinnedMesh : EditorGlyphs::StaticMesh;
		return {"Mesh " + std::to_string(index + 1), typeLabel, {SceneObjectType::Mesh, mesh.Entity}, mesh.bVisible, icon};
	}

	Entry BuildEntry(const std::optional<SkyEnvironment>& sky, std::size_t)
	{
		return {std::string_view(sky ? "Sky" : "Sky (Engine Default)"), "Sky", {SceneObjectType::Sky, EntityId::Invalid()}, !sky || sky->bEnabled, EditorGlyphs::Sky};
	}
}
