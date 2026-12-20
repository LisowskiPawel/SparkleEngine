#pragma once

#include "World/ECS/ComponentStorage.h"
#include "GameFramework/Public/World/WorldReadView.h"

namespace ECS
{
	class EntityRegistry final
	{
	public:
		EntityId Create();

		ComponentStorage<WorldCameraReadData> Cameras;
		ComponentStorage<WorldLightReadData> Lights;
		ComponentStorage<WorldMeshReadData> Meshes;

	private:
		EntityId::Slot m_entityCount = 0;
	};
}
