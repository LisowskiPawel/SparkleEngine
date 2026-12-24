#pragma once

#include "World/EntityId.h"

class EditorTransactionHistory;
struct SceneLightDesc;

void DrawLightProperties(const SceneLightDesc& current, EntityId entity, const char* kindLabel, EditorTransactionHistory& history);
