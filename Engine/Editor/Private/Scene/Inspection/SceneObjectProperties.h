#pragma once

#include "World/EntityId.h"

class Transform;
class EditorTransactionHistory;

namespace SceneObjectProperties
{
	void DrawTransform(EntityId entity, const Transform& current, EditorTransactionHistory& history);
}
