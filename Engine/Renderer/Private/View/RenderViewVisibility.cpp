#include "View/RenderViewVisibility.h"

#include "Assets/Public/Cooked/AlphaMode.h"
#include "View/Frustum.h"
#include "Scene/Preparation/PreparedRenderScene.h"
#include "View/RenderView.h"

#include <algorithm>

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

void EvaluateRenderViewVisibility(RenderViewVisibilityRun& run, std::uint32_t begin, std::uint32_t end) noexcept
{
	const std::size_t rangeBegin = (std::min<std::size_t>)(begin, run.Scene->primitives.size());
	const std::size_t rangeEnd = (std::min<std::size_t>)(end, run.Scene->primitives.size());
	for (std::size_t primitiveIndex = rangeBegin; primitiveIndex < rangeEnd; ++primitiveIndex)
	{
		const PreparedRenderPrimitive& primitive = run.Scene->primitives[primitiveIndex];
		const RenderMaterialClassification classification = ClassifyMaterial(primitive.MaterialAlphaMode);
		const bool bVisible = classification != RenderMaterialClassification::Rejected && Intersects(run.View->frustum, primitive.WorldBounds);

		run.Items[primitiveIndex] = bVisible
			? MeshRenderItem{
				.Object = primitive.Object,
				.DrawIndex = static_cast<std::uint32_t>(primitiveIndex),
				.Material = primitive.Material,
				.InstanceGroupIndex = primitive.InstanceGroupIndex,
				.Classification = classification
			}
			: MeshRenderItem{};
	}
}
