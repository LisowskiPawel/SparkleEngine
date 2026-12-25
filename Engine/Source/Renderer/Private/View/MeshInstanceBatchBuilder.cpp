#include "View/MeshInstanceBatchBuilder.h"

#include "View/MeshInstanceBatchSettings.h"
#include "Scene/Preparation/RenderPrimitivePreparation.h"
#include "ShaderData/MeshInstanceShaderData.h"

#include <algorithm>
#include <compare>
#include <cstdint>

struct MeshBatchKey final
{
	RenderPrimitiveViewRelevance Classification;
	std::uint64_t MaterialGeneration;
	std::uint32_t MaterialIndex;
	GpuMeshHandle Mesh;
	std::uint32_t MaterialSlot;
	std::uint64_t SkeletonAssetId;
	SceneMeshKind MeshKind;

	auto operator<=>(const MeshBatchKey&) const noexcept = default;
};

static MeshBatchKey MakeBatchKey(const PreparedRenderPrimitive& primitive, RenderPrimitiveViewRelevance classification) noexcept
{
	const auto& draw = primitive.Draw;
	return {
		.Classification = classification,
		.MaterialGeneration = primitive.Material.Generation,
		.MaterialIndex = primitive.Material.Index,
		.Mesh = draw.Geometry.Mesh,
		.MaterialSlot = draw.MaterialSlot,
		.SkeletonAssetId = draw.Skinning.SkeletonAssetId,
		.MeshKind = draw.Geometry.MeshKind
	};
}

static void AppendBatch(
	std::span<const PreparedRenderPrimitive> primitives,
	std::span<const std::size_t> itemIndices,
	MeshInstanceBatchBuildResult& result)
{
	const std::uint32_t firstInstance = static_cast<std::uint32_t>(result.RasterInstanceSlots.size());
	const MeshDraw& firstDraw = primitives[itemIndices.front()].Draw;
	const bool bSkeletal = firstDraw.Geometry.MeshKind == SceneMeshKind::Skeletal;
	bool bSkinningReady = true;
	for (const std::size_t itemIndex : itemIndices)
	{
		const auto& primitive = primitives[itemIndex];
		result.RasterInstanceSlots.push_back(primitive.Object.GetValue());
		const bool bHasPalette = !bSkeletal || primitive.Draw.Skinning.JointMatrixOffset != kInvalidMeshInstanceJointMatrixOffset;
		bSkinningReady = bSkinningReady && bHasPalette;
	}

	result.Batches.push_back(
		MeshInstanceBatch{
			.Mesh = firstDraw.Geometry.Mesh,
			.materialSlot = firstDraw.MaterialSlot,
			.firstInstance = firstInstance,
			.instanceCount = static_cast<std::uint32_t>(itemIndices.size()),
			.meshKind = firstDraw.Geometry.MeshKind,
			.bSkinningReady = bSkinningReady
		});
}

void MeshInstanceBatchBuilder::CollectCandidates(std::span<const PreparedRenderPrimitive> primitives, std::span<const RenderPrimitiveViewRelevance> visibility)
{
	m_candidates.clear();
	m_candidates.reserve(primitives.size());

	for (std::size_t index = 0; index < primitives.size(); ++index)
	{
		const auto& primitive = primitives[index];
		const bool bDrawable = primitive.Draw.Geometry.Mesh && primitive.Material;
		if (visibility[index] != RenderPrimitiveViewRelevance::Rejected && bDrawable)
		{
			m_candidates.push_back(index);
		}
	}
}

void MeshInstanceBatchBuilder::Build(
	std::span<const PreparedRenderPrimitive> primitives,
	std::span<const RenderPrimitiveViewRelevance> visibility,
	MeshInstanceBatchBuildResult& result)
{
	result.RasterInstanceSlots.clear();
	result.Batches.clear();
	CollectCandidates(primitives, visibility);

	const auto keyFor = [&](std::size_t index) { return MakeBatchKey(primitives[index], visibility[index]); };
	std::stable_sort(m_candidates.begin(),
	                 m_candidates.end(),
	                 [&](std::size_t left, std::size_t right)
	                 {
		                 const auto order = keyFor(left) <=> keyFor(right);
		                 return order == 0 ? primitives[left].Object < primitives[right].Object : order < 0;
	                 });

	const bool bAutoBatch = CVarRendererMeshAutoBatching.Get();
	for (std::size_t begin = 0; begin < m_candidates.size();)
	{
		std::size_t end = begin + 1;
		if (bAutoBatch)
		{
			const auto key = keyFor(m_candidates[begin]);
			while (end < m_candidates.size() && keyFor(m_candidates[end]) == key)
			{
				++end;
			}
		}

		AppendBatch(primitives, std::span(m_candidates).subspan(begin, end - begin), result);
		begin = end;
	}
}
