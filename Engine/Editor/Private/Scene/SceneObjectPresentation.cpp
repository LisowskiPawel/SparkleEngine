#include "Scene/SceneObjectPresentation.h"

#include "World/WorldReadView.h"

namespace SceneObjectPresentation
{
	struct LightPresentation final
	{
		const char* Label;
		EditorIcons::EditorIcon Icon;
	};

	static LightPresentation DescribeLight(SceneLightKind kind) noexcept
	{
		using EditorIcons::EditorIcon;
		switch (kind)
		{
			case SceneLightKind::Directional:
				return {"Directional Light", EditorIcon::DirectionalLight};
			case SceneLightKind::Point:
				return {"Point Light", EditorIcon::PointLight};
			case SceneLightKind::Spot:
				return {"Spot Light", EditorIcon::SpotLight};
			case SceneLightKind::Rect:
				return {"Rect Light", EditorIcon::RectLight};
			default:
				return {"Light", EditorIcon::Light};
		}
	}

	std::string_view Entry::GetLabel() const noexcept
	{
		return std::visit([](const auto& label) -> std::string_view { return label; }, Label);
	}

	Entry BuildEntry(const WorldCameraReadData& camera, std::size_t index)
	{
		Entry entry{std::string_view(camera.Name), "Camera", {SceneObjectType::Camera, camera.Entity}, camera.bVisible, EditorIcons::EditorIcon::Camera};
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
		const auto icon = mesh.Kind == SceneMeshKind::Skeletal ? EditorIcons::EditorIcon::SkinnedMesh : EditorIcons::EditorIcon::StaticMesh;
		return {"Mesh " + std::to_string(index + 1), typeLabel, {SceneObjectType::Mesh, mesh.Entity}, mesh.bVisible, icon};
	}

	Entry BuildEntry(const std::optional<SkyEnvironment>& sky, std::size_t)
	{
		return {std::string_view(sky ? "Sky" : "Sky (Engine Default)"), "Sky", {SceneObjectType::Sky, EntityId::Invalid()}, !sky || sky->bEnabled, EditorIcons::EditorIcon::Sky};
	}
}
