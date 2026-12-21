#pragma once

#include "World/EntityId.h"

class EditorTransactionHistory;
struct SceneLightDesc;

namespace SceneLightInspector
{
	void Build(const SceneLightDesc& sceneLight, EntityId lightEntity, const char* kindLabel, EditorTransactionHistory& transactionHistory);
}
