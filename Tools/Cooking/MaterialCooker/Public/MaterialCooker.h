// Prepares imported materials for the runtime: their descriptions and the textures that must be cooked for them.

#pragma once

#include "Assets/Public/Scene/Materials/MaterialDesc.h"

#include <span>
#include <vector>

struct ImportedMaterial;
struct TextureCookRequest;

namespace MaterialCooker
{
	// Texture references name the cooked textures the requests of CollectTextureCookRequests produce.
	std::vector<MaterialDesc> BuildMaterials(std::span<const ImportedMaterial> materials);
	std::vector<TextureCookRequest> CollectTextureCookRequests(std::span<const ImportedMaterial> materials);
}
