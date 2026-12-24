#pragma once

#include "Assets/Public/Scene/Materials/MaterialDesc.h"

#include <cstdint>
#include <vector>

struct RenderMaterialTable final
{
	std::vector<MaterialDesc> Values;
	std::uint32_t Generation = 0;
};
