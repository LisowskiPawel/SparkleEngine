#include "Scene/Preparation/Geometry/RenderPrimitivePreparation.h"

void PrepareRenderPrimitiveBounds(std::span<PreparedRenderPrimitive> primitives) noexcept
{
	for (PreparedRenderPrimitive& primitive : primitives)
	{
		primitive.WorldBounds = RenderMeshWorldBounds::Transform(primitive.Draw.Geometry, primitive.Draw.Transform.WorldMatrix);
	}
}
