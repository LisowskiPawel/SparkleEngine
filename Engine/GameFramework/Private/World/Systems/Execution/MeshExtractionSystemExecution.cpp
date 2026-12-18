#include "PCH.h"

#include "MeshExtractionSystemExecution.h"

#include "World/ECS/EntityRegistry.h"

namespace ECS
{
	MeshExtractionSystemExecution::MeshExtractionSystemExecution(const EntityRegistry& registry, std::uint32_t sceneIdentity, std::span<RenderObjectDynamicData> slots) :
	    m_registry(registry),
	    m_sceneIdentity(sceneIdentity),
	    m_slots(slots)
	{
	}

	std::uint32_t MeshExtractionSystemExecution::GetMeshCount() const noexcept
	{
		return static_cast<std::uint32_t>(m_registry.GetStorage<MeshInstance>().GetEntities().size());
	}

	bool MeshExtractionSystemExecution::Run(std::uint32_t begin, std::uint32_t end)
	{
		const auto entities = m_registry.GetStorage<MeshInstance>().GetEntities();
		for (std::uint32_t index = begin; index < end; ++index)
		{
			const auto entity = entities[index];
			const auto& transform = *m_registry.Get<WorldTransform>(entity);
			const auto& visibility = *m_registry.Get<Visibility>(entity);
			auto& slot = m_slots[index];
			slot.Object = RenderObjectId::FromParts(index, m_sceneIdentity);
			slot.WorldMatrix = transform.Matrix;
			DirectX::XMStoreFloat3x4(&slot.WorldInverseTranspose, DirectX::XMLoadFloat4x4(&transform.InverseTranspose));
			slot.bVisible = visibility.bVisible;
		}
		return true;
	}
}
