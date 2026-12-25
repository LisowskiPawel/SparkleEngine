// A scene primitive resolved for one frame, with the bounds views cull against.

#include "Scene/Preparation/RenderPrimitivePreparation.h"

void PrepareRenderPrimitiveBounds(std::span<PreparedRenderPrimitive> primitives) noexcept
{
	for (PreparedRenderPrimitive& primitive : primitives)
	{
		primitive.WorldBounds = RenderMeshWorldBounds::Transform(primitive.Draw.Geometry, primitive.Draw.Transform.WorldMatrix);
	}
}
