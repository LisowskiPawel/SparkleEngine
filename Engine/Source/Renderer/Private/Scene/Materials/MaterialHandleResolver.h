#pragma once

#include "GameFramework/Public/Scene/Materials/MaterialHandle.h"

#include <cstdint>

namespace MaterialHandleResolver
{
	std::uint32_t ResolveSlot(MaterialHandle handle, std::uint32_t materialGeneration, std::size_t materialCount);
}
