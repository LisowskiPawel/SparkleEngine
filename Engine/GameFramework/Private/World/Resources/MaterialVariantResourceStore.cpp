#include "PCH.h"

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

bool MaterialVariantResourceStore::CanSelect(MaterialVariantIndex index) const noexcept
{
	return index == kInvalidMaterialVariantIndex || index < m_names.size();
}

void MaterialVariantResourceStore::Select(MaterialVariantIndex index, ECS::GameWorldState& state) noexcept
{
	if (index == m_active)
	{
		return;
	}

	for (const MaterialVariantBinding& binding : m_bindings)
	{
		if (binding.Variant == m_active)
		{
			(void) state.WriteMeshMaterial(binding.Entity, binding.BaseMaterial);
		}
	}
	for (const MaterialVariantBinding& binding : m_bindings)
	{
		if (binding.Variant == index)
		{
			(void) state.WriteMeshMaterial(binding.Entity, binding.Material);
		}
	}
	m_active = index;
	state.NotifyResourceChanged();
}
