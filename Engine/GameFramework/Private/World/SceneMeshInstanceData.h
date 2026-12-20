#pragma once

#include "World/ECS/Components/RenderingComponents.h"

namespace ECS
{
	struct SceneMeshInstanceData final
	{
		WorldMeshReadData View;
		MeshInstance Binding;
	};
}
