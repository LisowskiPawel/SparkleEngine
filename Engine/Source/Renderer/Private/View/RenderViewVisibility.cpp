// Decides which prepared primitives a view draws and in which material class.

#include "View/RenderViewVisibility.h"

#include "Assets/Public/Scene/Materials/AlphaMode.h"
#include "View/Frustum.h"
#include "Scene/Preparation/RenderPrimitivePreparation.h"

static bool Intersects(const Frustum& frustum, const RenderMeshWorldBounds& bounds) noexcept
{
	for (const DirectX::XMFLOAT4& plane : frustum.planes)
	{
		const DirectX::XMFLOAT3 positive{plane.x >= 0.0f ? bounds.Max.x : bounds.Min.x, plane.y >= 0.0f ? bounds.Max.y : bounds.Min.y, plane.z >= 0.0f ? bounds.Max.z : bounds.Min.z};
		if (plane.x * positive.x + plane.y * positive.y + plane.z * positive.z + plane.w < 0.0f)
		{
			return false;
		}
	}
	return true;
}

static RenderPrimitiveViewRelevance ClassifyMaterial(AlphaMode alphaMode) noexcept
{
	switch (alphaMode)
	{
		case AlphaMode::Opaque:
			return RenderPrimitiveViewRelevance::Opaque;
		case AlphaMode::Mask:
			return RenderPrimitiveViewRelevance::AlphaTested;
		default:
			return RenderPrimitiveViewRelevance::Rejected;
	}
}

void EvaluateRenderViewVisibility(
	const Frustum& frustum,
	std::span<const PreparedRenderPrimitive> primitives,
	std::span<RenderPrimitiveViewRelevance> visibility) noexcept
{
	for (std::size_t index = 0; index < primitives.size(); ++index)
	{
		const auto& primitive = primitives[index];
		const auto classification = ClassifyMaterial(primitive.MaterialAlphaMode);
		const bool bVisible = classification != RenderPrimitiveViewRelevance::Rejected && Intersects(frustum, primitive.WorldBounds);
		visibility[index] = bVisible ? classification : RenderPrimitiveViewRelevance::Rejected;
	}
}
