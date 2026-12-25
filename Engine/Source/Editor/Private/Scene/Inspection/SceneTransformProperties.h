// The inspector's controls for where an object sits in the world: its location, rotation and scale.

#pragma once

#include "GameFramework/Public/World/EntityId.h"

class Transform;
class EditorTransactionHistory;

void DrawTransformProperties(EntityId entity, const Transform& current, EditorTransactionHistory& history);
