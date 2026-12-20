#include "World/Resources/MaterialVariantResourceStore.h"
#include "World/GameWorldState.h"

#include <utility>

void MaterialVariantResourceStore::Set(std::vector<std::string> names, std::vector<MaterialVariantBinding> bindings)
{
	m_names = std::move(names);
	m_bindings = std::move(bindings);
}

WorldMaterialVariantView MaterialVariantResourceStore::CaptureView() const
{
	return {.Names = m_names, .Active = m_active};
}

bool MaterialVariantResourceStore::Select(MaterialVariantIndex index, ECS::GameWorldState& state)
{
	if (index == m_active)
	{
		return true;
	}
	if (index != kInvalidMaterialVariantIndex && index >= m_names.size())
	{
		return false;
	}

	for (const MaterialVariantBinding& binding : m_bindings)
	{
		if (binding.Variant == m_active)
		{
			state.WriteMeshMaterial(binding.Entity, binding.BaseMaterial);
		}
	}
	for (const MaterialVariantBinding& binding : m_bindings)
	{
		if (binding.Variant == index)
		{
			state.WriteMeshMaterial(binding.Entity, binding.Material);
		}
	}
	m_active = index;
	return true;
}
