#include "World/ECS/EntityRegistry.h"

#include "Core/Public/Diagnostics/Error.h"

namespace ECS
{
	EntityId EntityRegistry::Create()
	{
		if (m_entityCount == EntityId::InvalidSlot)
		{
			throw Diagnostics::Error("The level exceeds the entity capacity.");
		}
		return EntityId(m_entityCount++, 1);
	}
}
