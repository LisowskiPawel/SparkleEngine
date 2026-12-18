#include "PCH.h"

#include "Scene/Inspection/SceneObjectProperties.h"
#include "Core/Public/Math/MathUtils.h"
#include "GameFramework/Public/Scene/Transform.h"
#include "Scene/Transactions/EditorTransactionHistory.h"
#include "Widgets/UiDetailsWidgets.h"

static bool EditTranslation(Transform& transform, const float (&defaultPosition)[3]) noexcept
{
	const auto position = transform.GetTranslation();
	float values[3] = {position.x, position.y, position.z};
	if (!EditorWidgets::EditDetailsFloat3("Location", values, 0.05f, -500.0f, 500.0f, "%.3f", defaultPosition))
	{
		return false;
	}

	transform.SetTranslation({values[0], values[1], values[2]});
	return true;
}

static bool EditRotation(Transform& transform) noexcept
{
	const auto rotation = transform.GetRotationEuler();
	const auto degrees = MathUtils::RadiansToDegrees(rotation);
	float values[3] = {degrees.x, degrees.y, degrees.z};
	const float defaultRotation[3] = {};
	if (!EditorWidgets::EditDetailsFloat3("Rotation", values, 0.1f, -360.0f, 360.0f, "%.2f", defaultRotation))
	{
		return false;
	}

	const DirectX::XMFLOAT3 editedDegrees{values[0], values[1], values[2]};
	const auto editedRadians = MathUtils::DegreesToRadians(editedDegrees);
	transform.SetRotationEuler(editedRadians);
	return true;
}

static bool EditScale(Transform& transform) noexcept
{
	const auto scale = transform.GetScale();
	float values[3] = {scale.x, scale.y, scale.z};
	const float defaultScale[3] = {1.0f, 1.0f, 1.0f};
	if (!EditorWidgets::EditDetailsFloat3("Scale", values, 0.01f, 0.001f, 100.0f, "%.3f", defaultScale))
	{
		return false;
	}

	transform.SetScale({values[0], values[1], values[2]});
	return true;
}

void SceneObjectProperties::DrawTransform(EntityId entity, const Transform& current, const float (&defaultPosition)[3], EditorTransactionHistory& history)
{
	if (!EditorWidgets::DrawDetailsCategory("Transform"))
	{
		return;
	}

	Transform transform = current;
	bool bChanged = EditTranslation(transform, defaultPosition);
	bChanged |= EditRotation(transform);
	bChanged |= EditScale(transform);
	if (bChanged)
	{
		history.Execute(SetLocalTransformCommand{entity, transform}, SetLocalTransformCommand{entity, current}, SceneEditInteraction::Continuous);
	}
}

void SceneObjectProperties::DrawVisibility(EntityId entity, bool bVisible, EditorTransactionHistory& history)
{
	if (!EditorWidgets::DrawDetailsCategory("Advanced", false))
	{
		return;
	}

	bool bEditedVisibility = bVisible;
	const bool bDefaultVisible = true;
	if (EditorWidgets::EditDetailsCheckbox("Visible", bEditedVisibility, &bDefaultVisible))
	{
		history.Execute(SetEntityVisibilityCommand{entity, bEditedVisibility}, SetEntityVisibilityCommand{entity, bVisible}, SceneEditInteraction::Continuous);
	}
}
