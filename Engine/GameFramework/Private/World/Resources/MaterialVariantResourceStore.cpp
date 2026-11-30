#include "PCH.h"

#include "World/Resources/MaterialVariantResourceStore.h"
#include "World/GameWorldState.h"

#include <utility>

void MaterialVariantResourceStore::Append(std::vector<MaterialVariantDesc> variants, std::vector<MaterialVariantBinding> bindings)
{
	const MaterialVariantIndex base = static_cast<MaterialVariantIndex>(m_variants.size());
	for (MaterialVariantDesc& variant : variants)
	{
		m_variants.push_back(std::move(variant));
	}
	for (MaterialVariantBinding& binding : bindings)
	{
		if (binding.Variant == kInvalidMaterialVariantIndex || !binding.Entity.IsValid())
		{
			continue;
		}
		binding.Variant += base;
		m_bindings.push_back(binding);
	}
}

WorldMaterialVariantView MaterialVariantResourceStore::CaptureView() const
{
	WorldMaterialVariantView view;
	view.Active = m_active;
	view.Names.reserve(m_variants.size());
	for (const MaterialVariantDesc& variant : m_variants)
	{
		view.Names.push_back(variant.name);
	}
	return view;
}

bool MaterialVariantResourceStore::CanSelect(MaterialVariantIndex index) const noexcept
{
	return index == kInvalidMaterialVariantIndex || index < m_variants.size();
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
