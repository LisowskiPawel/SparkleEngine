#pragma once

#include "Assets/SceneAssetPayload.h"
#include "Level/LevelDesc.h"

#include <cstdint>

namespace Assets
{
	struct SceneLoadPackage final
	{
		std::uint64_t RequestId = 0;
		std::uint64_t WorldGeneration = 0;
		std::uint64_t DocumentGeneration = 0;
		LevelDesc Level;
		SceneAssetPayload Payload;
	};
}
