#pragma once

#include "World/WorldMaterialVariantView.h"

#include "GameFramework/Public/Scene/Materials/MaterialHandle.h"
#include "GameFramework/Public/Scene/Materials/MaterialVariant.h"
#include "GameFramework/Public/World/EntityId.h"

#include <vector>

namespace ECS
{
	class GameWorldState;
}

struct MaterialVariantBinding final
{
	MaterialVariantIndex Variant = kInvalidMaterialVariantIndex;
	EntityId Entity;
	MaterialHandle Material;
	MaterialHandle BaseMaterial;
};

class MaterialVariantResourceStore final
{
public:
	WorldMaterialVariantView CaptureView() const;
	void Append(std::vector<MaterialVariantDesc> variants, std::vector<MaterialVariantBinding> bindings);

	bool CanSelect(MaterialVariantIndex index) const noexcept;
	void Select(MaterialVariantIndex index, ECS::GameWorldState& state) noexcept;

private:
	std::vector<MaterialVariantDesc> m_variants;
	std::vector<MaterialVariantBinding> m_bindings;
	MaterialVariantIndex m_active = kInvalidMaterialVariantIndex;
};
