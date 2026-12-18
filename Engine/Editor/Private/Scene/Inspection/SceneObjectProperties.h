#pragma once

#include "World/EntityId.h"

class Transform;
class EditorTransactionHistory;

namespace SceneObjectProperties
{
	void DrawTransform(EntityId entity, const Transform& current, const float (&defaultPosition)[3], EditorTransactionHistory& history);
	void DrawVisibility(EntityId entity, bool bVisible, EditorTransactionHistory& history);
}
