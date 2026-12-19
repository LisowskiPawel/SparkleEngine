#pragma once

#include "GameFramework/Public/World/SkyEnvironment.h"

#include <optional>

class EditorTransactionHistory;

namespace SceneSkyInspector
{
	void Build(const std::optional<SkyEnvironment>&, EditorTransactionHistory&);
}
