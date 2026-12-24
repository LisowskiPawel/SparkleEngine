#pragma once

#include "GameFramework/Public/World/EntityId.h"

class Transform;
class EditorTransactionHistory;

void DrawTransformProperties(EntityId entity, const Transform& current, EditorTransactionHistory& history);
