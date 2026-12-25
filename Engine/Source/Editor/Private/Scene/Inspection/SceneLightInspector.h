// The inspector's controls for a light, in the photometric units each light kind is authored in.

#pragma once

#include "GameFramework/Public/World/EntityId.h"

class EditorTransactionHistory;
struct SceneLightDesc;

void DrawLightProperties(const SceneLightDesc& current, EntityId entity, const char* kindLabel, EditorTransactionHistory& history);
