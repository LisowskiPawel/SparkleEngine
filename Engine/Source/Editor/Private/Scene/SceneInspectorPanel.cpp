// The inspector: lets the user view and edit the properties of the selected scene object.

#include "Scene/SceneInspectorPanel.h"

#include "Assets/Public/Scene/Lighting/LightPhotometry.h"
#include "Assets/Public/Scene/Transform.h"
#include "Icons/EditorGlyphs.h"
#include "Scene/EditorSceneSession.h"
#include "Scene/SceneObjectPresentation.h"

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

#include <cmath>
#include <optional>
#include <utility>

static bool EditVectorRow(const char* label, DirectX::XMFLOAT3& value, float speed, const char* format)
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
		bChanged |= ImGui::DragFloat("##Value", &value.x + axis, speed, 0.0f, 0.0f, format);
		ImGui::PopID();
	}

	ImGui::PopID();
	return bChanged;
}

static DirectX::XMFLOAT3 Scale(const DirectX::XMFLOAT3& value, float factor) noexcept
{
	DirectX::XMFLOAT3 scale = {value.x * factor, value.y * factor, value.z * factor};
	return scale;
}

// Where an object sits in the world: its location, rotation and scale.
static void DrawTransformProperties(EntityId entity, const Transform& current, EditorTransactionHistory& history)
{
	const bool bExpanded = ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen);
	const bool bSkipTransform = !bExpanded || !ImGui::BeginTable("##Transform", 4, ImGuiTableFlags_SizingStretchSame);
	if (bSkipTransform)
	{
		return;
	}

	DirectX::XMFLOAT3 location = current.GetTranslation();
	const auto rotationEuler = current.GetRotationEuler();
	constexpr float degreesPerRadian = DirectX::XMConvertToDegrees(1.0f);
	DirectX::XMFLOAT3 rotationDegrees = Scale(rotationEuler, degreesPerRadian);
	DirectX::XMFLOAT3 scale = current.GetScale();
	const bool bMoved = EditVectorRow("Location", location, 0.05f, "%.3f");
	const bool bRotated = EditVectorRow("Rotation", rotationDegrees, 0.1f, "%.2f");
	const bool bScaled = EditVectorRow("Scale", scale, 0.01f, "%.3f");
	ImGui::EndTable();

	const bool bPlacementChanged = bMoved || bRotated;
	const bool bTransformChanged = bPlacementChanged || bScaled;
	if (bTransformChanged)
	{
		constexpr float radiansPerDegree = DirectX::XMConvertToRadians(1.0f);
		const DirectX::XMFLOAT3 rotation = bRotated ? Scale(rotationDegrees, radiansPerDegree) : rotationEuler;
		history.Execute(SetLocalTransformCommand{entity, Transform(location, rotation, scale)}, SetLocalTransformCommand{entity, current}, SceneEditInteraction::Continuous);
	}
}

static bool EditDirection(const char* label, DirectX::XMFLOAT3& direction)
{
	const bool bEditDirection = ImGui::DragFloat3(label, &direction.x, 0.01f);
	return bEditDirection;
}

static bool EditAngle(const char* label, float& radians, const char* format)
{
	float degrees = DirectX::XMConvertToDegrees(radians);
	const bool bValueChanged = ImGui::DragFloat(label, &degrees, 0.1f, 0.0f, 0.0f, format);
	if (!bValueChanged)
	{
		return false;
	}

	radians = DirectX::XMConvertToRadians(degrees);
	return true;
}

static bool EditRotation(DirectX::XMFLOAT3& direction)
{
	// A direction edited by its components need not have unit length.
	const auto horizontalLength = std::hypot(direction.x, direction.z);
	const float currentPitch = std::atan2(direction.y, horizontalLength);
	const float currentYaw = std::atan2(direction.x, direction.z);
	float degrees[] = {DirectX::XMConvertToDegrees(currentPitch), DirectX::XMConvertToDegrees(currentYaw)};
	const bool bAnglesChanged = ImGui::DragFloat2("Pitch / Yaw (deg)", degrees, 0.1f, 0.0f, 0.0f, "%.2f");
	if (!bAnglesChanged)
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
	bool bChanged = ImGui::DragFloat("Intensity", &intensity, 10.0f);
	bChanged |= ImGui::Combo("Intensity Unit", &selected, "Candela\0Lumen\0Nit (cd/m^2)\0");
	unit = static_cast<LocalLightUnit>(selected);
	return bChanged;
}

// The number changes with the unit, so the light keeps its brightness. A light without an area has none in Nit, so its number stays.
static float RescaleIntensity(float intensity, float previousCandelaPerUnit, float candelaPerUnit) noexcept
{
	const bool bConvertible = previousCandelaPerUnit > 0.0f && candelaPerUnit > 0.0f;
	const auto rescaleIntensity = bConvertible ? intensity * previousCandelaPerUnit / candelaPerUnit : intensity;
	return rescaleIntensity;
}

static bool EditExtent(float& attenuationRange, float& sourceRadius)
{
	bool bChanged = ImGui::DragFloat("Range (m)", &attenuationRange, 0.05f);
	bChanged |= ImGui::DragFloat("Radius (m)", &sourceRadius, 0.01f);
	return bChanged;
}

static bool EditDirectional(DirectionalLightDesc& light, bool& bCastShadow)
{
	bool bChanged = ImGui::DragFloat("Illuminance (lux)", &light.Illuminance, 100.0f);
	bChanged |= EditDirection("Direction", light.WorldDirection);
	bChanged |= ImGui::Checkbox("Cast Shadow", &bCastShadow);
	bChanged |= EditAngle("Angular Size (deg)", light.AngularSizeRadians, "%.3f");
	return bChanged;
}

static bool EditPoint(PointLightDesc& light)
{
	const float previousCandelaPerUnit = GetCandelaPerUnit(light);
	bool bChanged = EditIntensity(light.Intensity, light.Unit);
	const auto candelaPerUnit = GetCandelaPerUnit(light);
	light.Intensity = RescaleIntensity(light.Intensity, previousCandelaPerUnit, candelaPerUnit);
	bChanged |= EditExtent(light.AttenuationRange, light.SourceRadius);
	return bChanged;
}

static bool EditSpot(SpotLightDesc& light)
{
	const float previousCandelaPerUnit = GetCandelaPerUnit(light);
	bool bChanged = EditIntensity(light.Intensity, light.Unit);
	const auto candelaPerUnit = GetCandelaPerUnit(light);
	light.Intensity = RescaleIntensity(light.Intensity, previousCandelaPerUnit, candelaPerUnit);
	bChanged |= EditExtent(light.AttenuationRange, light.SourceRadius);
	bChanged |= EditDirection("Direction", light.WorldDirection);
	bChanged |= EditAngle("Inner Angle (deg)", light.InnerAngleRadians, "%.2f");
	bChanged |= EditAngle("Outer Angle (deg)", light.OuterAngleRadians, "%.2f");
	return bChanged;
}

static bool EditRect(RectLightDesc& light, bool& bCastShadow)
{
	const float previousCandelaPerUnit = GetCandelaPerUnit(light);
	bool bChanged = EditIntensity(light.Intensity, light.Unit);
	const auto candelaPerUnit = GetCandelaPerUnit(light);
	light.Intensity = RescaleIntensity(light.Intensity, previousCandelaPerUnit, candelaPerUnit);
	bChanged |= EditDirection("Direction", light.WorldDirection);
	bChanged |= EditDirection("Tangent", light.WorldTangent);
	bChanged |= ImGui::DragFloat("Width (m)", &light.Width, 0.05f);
	bChanged |= ImGui::DragFloat("Height (m)", &light.Height, 0.05f);
	bChanged |= ImGui::Checkbox("Cast Shadow", &bCastShadow);
	return bChanged;
}

static bool EditPayload(SceneLightDesc& light)
{
	{
		DirectionalLightDesc* directional = std::get_if<DirectionalLightDesc>(&light.Payload);
		const bool bHasDirectional = static_cast<bool>(directional);
		if (bHasDirectional)
		{
			const bool bEditPayload = EditDirectional(*directional, light.Common.bCastShadow);
			return bEditPayload;
		}
	}

	{
		PointLightDesc* point = std::get_if<PointLightDesc>(&light.Payload);
		const bool bHasPoint = static_cast<bool>(point);
		if (bHasPoint)
		{
			const bool bEditPayload = EditPoint(*point);
			return bEditPayload;
		}
	}

	{
		SpotLightDesc* spot = std::get_if<SpotLightDesc>(&light.Payload);
		const bool bHasSpot = static_cast<bool>(spot);
		if (bHasSpot)
		{
			const bool bEditPayload = EditSpot(*spot);
			return bEditPayload;
		}
	}

	const bool bEditPayload = EditRect(std::get<RectLightDesc>(light.Payload), light.Common.bCastShadow);
	return bEditPayload;
}

// A light is edited in the photometric units its kind is authored in.
static void DrawLightProperties(const SceneLightDesc& current, EntityId entity, const char* kindLabel, EditorTransactionHistory& history)
{
	SceneLightDesc draft = current;
	bool bChanged = false;
	const bool bExpanded = ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen);
	if (bExpanded)
	{
		bChanged = ImGui::ColorEdit3("Color", &draft.Common.Color.x, ImGuiColorEditFlags_Float | ImGuiColorEditFlags_HDR);
		bChanged |= ImGui::DragFloat("Temperature (K)", &draft.Common.TemperatureKelvin, 10.0f, 0.0f, 0.0f, "%.0f");
		ImGui::SetItemTooltip("Tints the color as a black body. Zero uses the color alone.");
	}

	DirectionalLightDesc* directional = std::get_if<DirectionalLightDesc>(&draft.Payload);
	const bool bShowTransform = directional && ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen);
	if (bShowTransform)
	{
		bChanged |= EditRotation(directional->WorldDirection);
	}

	const bool bShowLight = current.GetKind() != SceneLightKind::Unknown && ImGui::CollapsingHeader(kindLabel, ImGuiTreeNodeFlags_DefaultOpen);
	if (bShowLight)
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
	const std::string heading = EditorGlyphs::Label(entry.Glyph, entry.Label);
	ImGui::SeparatorText(heading.c_str());
	ImGui::TextDisabled("%s", entry.TypeLabel);
}

static void DrawCameraProperties(const WorldCameraReadData& camera, EditorTransactionHistory& history)
{
	const auto& localTransform = camera.GetLocalTransform();
	DrawTransformProperties(camera.Entity, localTransform, history);

	const bool bExpanded = ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen);
	if (!bExpanded)
	{
		return;
	}

	CameraDesc draft = camera.Description;
	bool bChanged = ImGui::DragFloat("Field of View (deg)", &draft.FovYDegrees, 0.1f, 0.0f, 0.0f, "%.1f");
	bChanged |= ImGui::DragFloat("Near Clip (m)", &draft.NearZ, 0.01f);
	bChanged |= ImGui::DragFloat("Far Clip (m)", &draft.FarZ, 1.0f);
	if (bChanged)
	{
		history.Execute(SetCameraDescriptionCommand{camera.Entity, draft}, SetCameraDescriptionCommand{camera.Entity, camera.Description}, SceneEditInteraction::Continuous);
	}
}

static void DrawMeshProperties(const WorldMeshReadData& mesh, EditorTransactionHistory& history)
{
	DrawTransformProperties(mesh.Entity, mesh.LocalTransform, history);
	const bool bExpanded = ImGui::CollapsingHeader("Mesh", ImGuiTreeNodeFlags_DefaultOpen);
	if (bExpanded)
	{
		ImGui::Text("Asset ID: %llu", static_cast<unsigned long long>(mesh.MeshAssetId));
		const bool bMaterialValid = mesh.Material.IsValid();
		if (bMaterialValid)
		{
			const auto index = mesh.Material.GetIndex();
			ImGui::Text("Material: %u", index);
		}
	}
}

static bool EditSkyRendering(SceneSkyDesc& sky)
{
	bool bChanged = ImGui::ColorEdit3("Color", &sky.Color.x, ImGuiColorEditFlags_Float | ImGuiColorEditFlags_HDR);
	bChanged |= ImGui::DragFloat("Luminance (cd/m^2)", &sky.Image.Luminance, 10.0f);
	bChanged |= EditAngle("Rotation", sky.RotationRadians, "%.0f deg");
	bChanged |= ImGui::InputText("Texture", &sky.Image.TexturePath);
	return bChanged;
}

static void DrawSkyProperties(const std::optional<SceneSkyDesc>& current, EditorTransactionHistory& history)
{
	const bool bExpanded = ImGui::CollapsingHeader("Sky", ImGuiTreeNodeFlags_DefaultOpen);
	if (!bExpanded)
	{
		return;
	}

	bool bOverride = current.has_value();
	const bool bOverrideDefaultChanged = ImGui::Checkbox("Override Default", &bOverride);
	if (bOverrideDefaultChanged)
	{
		const std::optional<SceneSkyDesc> edited = bOverride ? std::optional(SceneSkyDesc{}) : std::nullopt;
		history.Execute(SetSkyEnvironmentCommand{edited}, SetSkyEnvironmentCommand{current});
		return;
	}

	const bool bHasCurrent = static_cast<bool>(current);
	if (!bHasCurrent)
	{
		return;
	}

	SceneSkyDesc after = *current;
	const bool bEditSkyRendering = EditSkyRendering(after);
	if (bEditSkyRendering)
	{
		const bool bTextureChanged = after.Image.TexturePath != current->Image.TexturePath;
		if (bTextureChanged)
		{
			// The turn and the pictures that follow belonged to the old one.
			after.Image.RotationRadians = 0.0f;
			after.SecondImage = {.Luminance = 0.0f};
			after.NextTexturePath.clear();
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
		{
			const auto& cameras = world.GetCameras();
			{
				const WorldCameraReadData* camera = FindSceneObject(cameras, selection.Entity);
				const bool bHasCamera = static_cast<bool>(camera);
				if (bHasCamera)
				{
					const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(*camera, camera - cameras.data());
					DrawSelectionHeader(entry);
					DrawCameraProperties(*camera, history);
				}
			}

			break;
		}

		case SceneObjectType::Light:
		{
			const auto& lights = world.GetLights();
			{
				const WorldLightReadData* light = FindSceneObject(lights, selection.Entity);
				const bool bHasLight = static_cast<bool>(light);
				if (bHasLight)
				{
					const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(*light, light - lights.data());
					DrawSelectionHeader(entry);
					DrawLightProperties(light->Description, light->Entity, entry.TypeLabel, history);
				}
			}

			break;
		}

		case SceneObjectType::Sky:
		{
			const auto& skyEnvironment = world.GetSkyEnvironment();
			const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(skyEnvironment);
			DrawSelectionHeader(entry);
			DrawSkyProperties(skyEnvironment, history);
			break;
		}

		case SceneObjectType::Mesh:
		{
			const auto& meshes = world.GetMeshes();
			{
				const WorldMeshReadData* mesh = FindSceneObject(meshes, selection.Entity);
				const bool bHasMesh = static_cast<bool>(mesh);
				if (bHasMesh)
				{
					const SceneObjectPresentation::Entry entry = SceneObjectPresentation::BuildEntry(*mesh, mesh - meshes.data());
					DrawSelectionHeader(entry);
					DrawMeshProperties(*mesh, history);
				}
			}

			break;
		}

		case SceneObjectType::None:
		default:
			ImGui::TextDisabled("Select an object from the scene outliner to inspect its properties.");
			break;
	}
}

static void DrawEditFailure(EditorTransactionHistory& history)
{
	const std::optional<std::string>& failure = history.GetEditFailure();
	const bool bHasFailure = static_cast<bool>(failure);
	if (!bHasFailure)
	{
		return;
	}

	ImGui::TextWrapped("Edit not applied: %s", failure->c_str());
	const bool bButtonPressed = ImGui::SmallButton("Dismiss edit failure");
	if (bButtonPressed)
	{
		history.DismissEditFailure();
	}
}

void DrawSceneInspector(EditorSceneSession& scene)
{
	const bool bGetWorld = static_cast<bool>(scene.GetWorld().IsValid());
	if (!bGetWorld)
	{
		ImGui::TextDisabled("Scene inspector unavailable");
		return;
	}

	auto& history = scene.GetHistory();
	DrawEditFailure(history);
	ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * 0.45f);
	DrawSelection(scene);
	ImGui::PopItemWidth();
}
