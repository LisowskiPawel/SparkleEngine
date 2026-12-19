#pragma once

#include "Assets/Public/Cooked/CookedSceneManifest.h"

#include <cstdint>
#include <string>

namespace ECS
{
	struct MeshSourceIdentity final
	{
		std::uint64_t SourceInstanceId = 0;
		std::uint32_t SourceNodeIndex = Assets::kInvalidCookedSceneSourceNodeIndex;
		std::uint32_t SourceRecord = 0;
	};

	struct Name final
	{
		std::string Value;
	};
}
