#pragma once

#include "Assets/SceneAssetPayload.h"
#include "GameFramework/Public/World/SkyEnvironment.h"

#include <cstddef>
#include <optional>

namespace Assets
{
	struct SceneLoadPackage final
	{
		std::size_t AuthoredLightCount = 0;
		std::size_t ActiveCamera = 0;
		std::optional<SkyEnvironment> Sky;
		SceneAssetPayload Payload;
	};
}
