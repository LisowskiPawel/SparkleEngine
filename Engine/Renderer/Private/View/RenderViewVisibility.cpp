#include "View/RenderViewVisibility.h"

#include "Assets/Public/Cooked/AlphaMode.h"
#include "View/Frustum.h"
#include "Scene/Preparation/Geometry/RenderPrimitivePreparation.h"

static bool Intersects(const Frustum& frustum, const RenderMeshWorldBounds& bounds) noexcept
{
	if (!bounds.bValid)
	{
		return true;
	}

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

static RenderMaterialClassification ClassifyMaterial(std::uint32_t alphaMode) noexcept
{
	switch (static_cast<AlphaMode>(alphaMode))
	{
		case AlphaMode::Opaque:
			return RenderMaterialClassification::Opaque;
		case AlphaMode::Mask:
			return RenderMaterialClassification::AlphaTested;
		default:
			return RenderMaterialClassification::Rejected;
	}
}

void EvaluateRenderViewVisibility(
	const Frustum& frustum,
	std::span<const PreparedRenderPrimitive> primitives,
	std::span<RenderMaterialClassification> visibility) noexcept
{
	for (std::size_t index = 0; index < primitives.size(); ++index)
	{
		const auto& primitive = primitives[index];
		const auto classification = ClassifyMaterial(primitive.MaterialAlphaMode);
		const bool bVisible = classification != RenderMaterialClassification::Rejected && Intersects(frustum, primitive.WorldBounds);
		visibility[index] = bVisible ? classification : RenderMaterialClassification::Rejected;
	}
}
