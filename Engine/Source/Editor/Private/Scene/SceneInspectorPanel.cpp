// The inspector: lets the user view and edit the properties of the selected scene object.

#include "Scene/SceneInspectorPanel.h"

#include "Assets/Public/Scene/Lighting/LightPhotometry.h"
#include "Assets/Public/Scene/Transform.h"
#include "Icons/EditorGlyphs.h"
#include "Scene/EditorSceneSession.h"
#include "Scene/SceneObjectPresentation.h"

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

#include <cfloat>
#include <cmath>
#include <optional>
#include <utility>

static bool EditVectorRow(const char* label, DirectX::XMFLOAT3& value, float speed, float minimum, float maximum, const char* format)
{
	ImGui::PushID(label);
	ImGui::TableNextRow();
	ImGui::TableSetColumnIndex(0);
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted(label);

	constexpr const char* axes[] = {"X", "Y", "Z"};
	constexpr ImVec4 colors[] = {{0.88f, 0.39f, 0.39f, 1.0f}, {0.52f, 0.76f, 0.42f, 1.0f}, {0.40f, 0.61f, 0.90f, 1.0f}};
	bool bChanged = false;
	for (int axis = 0; axis < 3; ++axis)
	{
		ImGui::TableSetColumnIndex(axis + 1);
		ImGui::AlignTextToFramePadding();
		ImGui::TextColored(colors[axis], "%s", axes[axis]);
		ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
		ImGui::SetNextItemWidth(-1.0f);
		ImGui::PushID(axis);
		bChanged |= ImGui::DragFloat("##Value", &value.x + axis, speed, minimum, maximum, format);
		ImGui::PopID();
	}
	ImGui::PopID();
	return bChanged;
}

// A typed value is kept in range as well, and a quantity of light has no upper bound.
static bool EditQuantity(const char* label, float& value, float speed)
{
	return ImGui::DragFloat(label, &value, speed, 0.0f, FLT_MAX, "%.3f", ImGuiSliderFlags_AlwaysClamp);
}

static DirectX::XMFLOAT3 Scale(const DirectX::XMFLOAT3& value, float factor) noexcept
{
	return {value.x * factor, value.y * factor, value.z * factor};
}

// Where an object sits in the world: its location, rotation and scale.
static void DrawTransformProperties(EntityId entity, const Transform& current, EditorTransactionHistory& history)
{
	if (!ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen) || !ImGui::BeginTable("##Transform", 4, ImGuiTableFlags_SizingStretchSame))
	{
		return;
	}

	DirectX::XMFLOAT3 location = current.GetTranslation();
	DirectX::XMFLOAT3 rotationDegrees = Scale(current.GetRotationEuler(), DirectX::XMConvertToDegrees(1.0f));
	DirectX::XMFLOAT3 scale = current.GetScale();
	const bool bMoved = EditVectorRow("Location", location, 0.05f, -500.0f, 500.0f, "%.3f");
	const bool bRotated = EditVectorRow("Rotation", rotationDegrees, 0.1f, -360.0f, 360.0f, "%.2f");
	const bool bScaled = EditVectorRow("Scale", scale, 0.01f, 0.001f, 100.0f, "%.3f");
	ImGui::EndTable();

	const bool bPlacementChanged = bMoved || bRotated;
	if (bPlacementChanged || bScaled)
	{
		const DirectX::XMFLOAT3 rotation = bRotated ? Scale(rotationDegrees, DirectX::XMConvertToRadians(1.0f)) : current.GetRotationEuler();
		history.Execute(SetLocalTransformCommand{entity, Transform(location, rotation, scale)}, SetLocalTransformCommand{entity, current}, SceneEditInteraction::Continuous);
	}
}

static bool EditDirection(const char* label, DirectX::XMFLOAT3& direction)
{
	return ImGui::DragFloat3(label, &direction.x, 0.01f, -1.0f, 1.0f, "%.3f");
}

static bool EditAngle(const char* label, float& radians, float maxDegrees, const char* format)
{
	float degrees = DirectX::XMConvertToDegrees(radians);
	if (!ImGui::DragFloat(label, &degrees, 0.1f, 0.0f, maxDegrees, format))
	{
		return false;
	}
	radians = DirectX::XMConvertToRadians(degrees);
	return true;
}

static bool EditRotation(DirectX::XMFLOAT3& direction)
{
	// A direction edited by its components need not have unit length.
	const float currentPitch = std::atan2(direction.y, std::hypot(direction.x, direction.z));
	const float currentYaw = std::atan2(direction.x, direction.z);
	float degrees[] = {DirectX::XMConvertToDegrees(currentPitch), DirectX::XMConvertToDegrees(currentYaw)};
	if (!ImGui::DragFloat2("Pitch / Yaw (deg)", degrees, 0.1f, -360.0f, 360.0f, "%.2f"))
	{
		return false;
	}
	const float pitch = DirectX::XMConvertToRadians(degrees[0]);
	const float yaw = DirectX::XMConvertToRadians(degrees[1]);
	direction = {std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)};
	return true;
}

static bool EditIntensity(float& intensity, LocalLightUnit& unit)
{
	int selected = static_cast<int>(unit);
	bool bChanged = EditQuantity("Intensity", intensity, 10.0f);
	bChanged |= ImGui::Combo("Intensity Unit", &selected, "Candela\0Lumen\0Nit (cd/m^2)\0");
	unit = static_cast<LocalLightUnit>(selected);
	return bChanged;
}

// The number changes with the unit, so the light keeps its brightness. A light without an area has none in Nit, so its number stays.
static float RescaleIntensity(float intensity, float previousCandelaPerUnit, float candelaPerUnit) noexcept
{
	const bool bConvertible = previousCandelaPerUnit > 0.0f && candelaPerUnit > 0.0f;
	return bConvertible ? intensity * previousCandelaPerUnit / candelaPerUnit : intensity;
}

static bool EditExtent(float& attenuationRange, float& sourceRadius)
{
	bool bChanged = ImGui::DragFloat("Range (m)", &attenuationRange, 0.05f, 0.0f, 500.0f, "%.3f");
	bChanged |= ImGui::DragFloat("Radius (m)", &sourceRadius, 0.01f, 0.0f, 25.0f, "%.3f");
	return bChanged;
}

static bool EditDirectional(DirectionalLightDesc& light, bool& bCastShadow)
{
	bool bChanged = EditQuantity("Illuminance (lux)", light.illuminance, 100.0f);
	bChanged |= EditDirection("Direction", light.direction);
	bChanged |= ImGui::Checkbox("Cast Shadow", &bCastShadow);
	bChanged |= EditAngle("Angular Size (deg)", light.angularSizeRadians, 30.0f, "%.3f");
	return bChanged;
}

static bool EditPoint(PointLightDesc& light)
{
	const float previousCandelaPerUnit = GetCandelaPerUnit(light);
	bool bChanged = EditIntensity(light.intensity, light.unit);
	light.intensity = RescaleIntensity(light.intensity, previousCandelaPerUnit, GetCandelaPerUnit(light));
	bChanged |= EditExtent(light.attenuationRange, light.sourceRadius);
	return bChanged;
}

static bool EditSpot(SpotLightDesc& light)
{
	const float previousCandelaPerUnit = GetCandelaPerUnit(light);
	bool bChanged = EditIntensity(light.intensity, light.unit);
	light.intensity = RescaleIntensity(light.intensity, previousCandelaPerUnit, GetCandelaPerUnit(light));
	bChanged |= EditExtent(light.attenuationRange, light.sourceRadius);
	bChanged |= EditDirection("Direction", light.direction);
	bChanged |= EditAngle("Inner Angle (deg)", light.innerAngleRadians, 180.0f, "%.2f");
	bChanged |= EditAngle("Outer Angle (deg)", light.outerAngleRadians, 180.0f, "%.2f");
	return bChanged;
}

static bool EditRect(RectLightDesc& light, bool& bCastShadow)
{
	const float previousCandelaPerUnit = GetCandelaPerUnit(light);
	bool bChanged = EditIntensity(light.intensity, light.unit);
	light.intensity = RescaleIntensity(light.intensity, previousCandelaPerUnit, GetCandelaPerUnit(light));
	bChanged |= EditDirection("Direction", light.direction);
	bChanged |= EditDirection("Tangent", light.tangent);
	bChanged |= ImGui::DragFloat("Width (m)", &light.width, 0.05f, 0.0f, 100.0f, "%.3f");
	bChanged |= ImGui::DragFloat("Height (m)", &light.height, 0.05f, 0.0f, 100.0f, "%.3f");
	bChanged |= ImGui::Checkbox("Cast Shadow", &bCastShadow);
	return bChanged;
}

static bool EditPayload(SceneLightDesc& light)
{
	if (DirectionalLightDesc* directional = std::get_if<DirectionalLightDesc>(&light.payload))
	{
		return EditDirectional(*directional, light.common.bCastShadow);
	}
	if (PointLightDesc* point = std::get_if<PointLightDesc>(&light.payload))
	{
		return EditPoint(*point);
	}
	if (SpotLightDesc* spot = std::get_if<SpotLightDesc>(&light.payload))
	{
		return EditSpot(*spot);
	}
	return EditRect(std::get<RectLightDesc>(light.payload), light.common.bCastShadow);
}

// A light is edited in the photometric units its kind is authored in.
static void DrawLightProperties(const SceneLightDesc& current, EntityId entity, const char* kindLabel, EditorTransactionHistory& history)
{
	SceneLightDesc draft = current;
	bool bChanged = false;
	if (ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen))
	{
		bChanged = ImGui::ColorEdit3("Color", &draft.common.color.x, ImGuiColorEditFlags_Float);
		bChanged |= ImGui::DragFloat("Temperature (K)", &draft.common.temperatureKelvin, 10.0f, 0.0f, 15000.0f, "%.0f");
		ImGui::SetItemTooltip("Tints the color as a black body. Zero uses the color alone.");
	}
	DirectionalLightDesc* directional = std::get_if<DirectionalLightDesc>(&draft.payload);
	if (directional && ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen))
	{
		bChanged |= EditRotation(directional->direction);
	}
	if (current.GetKind() != SceneLightKind::Unknown && ImGui::CollapsingHeader(kindLabel, ImGuiTreeNodeFlags_DefaultOpen))
	{
		bChanged |= EditPayload(draft);
	}
	if (bChanged)
	{
		history.Execute(SetLightDescriptionCommand{entity, std::move(draft)}, SetLightDescriptionCommand{entity, current}, SceneEditInteraction::Continuous);
	}
}

static void DrawSelectionHeader(const SceneObjectPresentation::Entry& entry)
{
	ImGui::SeparatorText(EditorGlyphs::Label(entry.Glyph, entry.Label).c_str());
	ImGui::TextDisabled("%s", entry.TypeLabel);
}

static void DrawCameraProperties(const WorldCameraReadData& camera, EditorTransactionHistory& history)
{
	DrawTransformProperties(camera.Entity, camera.GetLocalTransform(), history);
	if (!ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen))
	{
		return;
	}

	CameraDesc draft = camera.Description;
	bool bChanged = ImGui::DragFloat("Field of View (deg)", &draft.fovYDegrees, 0.1f, 1.0f, 179.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
	bChanged |= ImGui::DragFloat("Near Clip (m)", &draft.nearZ, 0.01f, 0.001f, draft.farZ, "%.3f", ImGuiSliderFlags_AlwaysClamp);
	bChanged |= ImGui::DragFloat("Far Clip (m)", &draft.farZ, 1.0f, draft.nearZ, 100000.0f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
	if (bChanged)
	{
		history.Execute(SetCameraDescriptionCommand{camera.Entity, draft}, SetCameraDescriptionCommand{camera.Entity, camera.Description}, SceneEditInteraction::Continuous);
	}
}

static void DrawMeshProperties(const WorldMeshReadData& mesh, EditorTransactionHistory& history)
{
	DrawTransformProperties(mesh.Entity, mesh.LocalTransform, history);
	if (ImGui::CollapsingHeader("Mesh", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Text("Asset ID: %llu", static_cast<unsigned long long>(mesh.MeshAssetId));
		if (mesh.Material.IsValid())
		{
			ImGui::Text("Material: %u", mesh.Material.GetIndex());
		}
	}
}

static bool EditSkyRendering(SceneSkyDesc& sky)
{
	bool bChanged = ImGui::ColorEdit3("Color", &sky.color.x, ImGuiColorEditFlags_Float);
	bChanged |= EditQuantity("Luminance (cd/m^2)", sky.image.luminance, 10.0f);
	bChanged |= ImGui::SliderAngle("Rotation", &sky.rotationRadians, -180.0f, 180.0f);
	bChanged |= ImGui::InputText("Texture", &sky.image.texturePath);
	return bChanged;
}

static void DrawSkyProperties(const std::optional<SceneSkyDesc>& current, EditorTransactionHistory& history)
{
	if (!ImGui::CollapsingHeader("Sky", ImGuiTreeNodeFlags_DefaultOpen))
	{
		return;
	}

	bool bOverride = current.has_value();
	if (ImGui::Checkbox("Override Default", &bOverride))
	{
		const std::optional<SceneSkyDesc> edited = bOverride ? std::optional(SceneSkyDesc{}) : std::nullopt;
		history.Execute(SetSkyEnvironmentCommand{edited}, SetSkyEnvironmentCommand{current});
		return;
	}
	if (!current)
	{
		return;
	}

	SceneSkyDesc after = *current;
	if (EditSkyRendering(after))
	{
		const bool bTextureChanged = after.image.texturePath != current->image.texturePath;
		if (bTextureChanged)
		{
			// The turn and the pictures that follow belonged to the old one.
			after.image.rotationRadians = 0.0f;
			after.secondImage = {.luminance = 0.0f};
			after.nextTexturePath.clear();
		}
		history.Execute(SetSkyEnvironmentCommand{after}, SetSkyEnvironmentCommand{current}, SceneEditInteraction::Continuous);
	}
}

static void DrawSelection(EditorSceneSession& scene)
{
	const WorldReadView& world = scene.GetWorld();
	const SceneObjectSelection& selection = scene.GetSelection();
	EditorTransactionHistory& history = scene.GetHistory();
	switch (selection.Type)
	{
		case SceneObjectType::Camera:
			if (const WorldCameraReadData* camera = FindSceneObject(world.GetCameras(), selection.Entity))
			{
				const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(*camera, camera - world.GetCameras().data());
				DrawSelectionHeader(entry);
				DrawCameraProperties(*camera, history);
			}
			break;
		case SceneObjectType::Light:
			if (const WorldLightReadData* light = FindSceneObject(world.GetLights(), selection.Entity))
			{
				const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(*light, light - world.GetLights().data());
				DrawSelectionHeader(entry);
				DrawLightProperties(light->Description, light->Entity, entry.TypeLabel, history);
			}
			break;
		case SceneObjectType::Sky:
		{
			const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(world.GetSkyEnvironment());
			DrawSelectionHeader(entry);
			DrawSkyProperties(world.GetSkyEnvironment(), history);
			break;
		}
		case SceneObjectType::Mesh:
			if (const WorldMeshReadData* mesh = FindSceneObject(world.GetMeshes(), selection.Entity))
			{
				const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(*mesh, mesh - world.GetMeshes().data());
				DrawSelectionHeader(entry);
				DrawMeshProperties(*mesh, history);
			}
			break;
		case SceneObjectType::None:
		default:
			ImGui::TextDisabled("Select an object from the scene outliner to inspect its properties.");
			break;
	}
}

static void DrawEditFailure(EditorTransactionHistory& history)
{
	const std::optional<std::string>& failure = history.GetEditFailure();
	if (!failure)
	{
		return;
	}

	ImGui::TextWrapped("Edit not applied: %s", failure->c_str());
	if (ImGui::SmallButton("Dismiss edit failure"))
	{
		history.DismissEditFailure();
	}
}

void DrawSceneInspector(EditorSceneSession& scene)
{
	if (!scene.GetWorld().IsValid())
	{
		ImGui::TextDisabled("Scene inspector unavailable");
		return;
	}

	DrawEditFailure(scene.GetHistory());
	ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * 0.45f);
	DrawSelection(scene);
	ImGui::PopItemWidth();
}
