#include "View/MeshInstanceBatchBuilder.h"

#include "Debug/RendererCVars.h"
#include "Scene/Preparation/Geometry/RenderPrimitivePreparation.h"
#include "ShaderData/MeshInstanceShaderData.h"

#include <algorithm>
#include <compare>
#include <cstdint>

struct MeshBatchKey final
{
	RenderMaterialClassification Classification;
	std::uint64_t MaterialGeneration;
	std::uint32_t MaterialIndex;
	GpuMeshHandle Mesh;
	std::uint32_t MaterialSlot;
	std::uint64_t SkeletonAssetId;
	SceneMeshKind MeshKind;

	auto operator<=>(const MeshBatchKey&) const noexcept = default;
};

static MeshBatchKey MakeBatchKey(const PreparedRenderPrimitive& primitive, RenderMaterialClassification classification) noexcept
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

void MeshInstanceBatchBuilder::CollectCandidates(
	std::span<const PreparedRenderPrimitive> primitives,
	std::span<const RenderMaterialClassification> visibility,
	std::size_t instanceGroupCount)
{
	m_candidates.clear();
	m_candidates.reserve(primitives.size());
	m_groupItems.resize(instanceGroupCount);
	m_preservedGroups.assign(instanceGroupCount, false);
	for (auto& items : m_groupItems)
	{
		items.clear();
	}

	for (std::size_t index = 0; index < primitives.size(); ++index)
	{
		const auto& primitive = primitives[index];
		const bool bDrawable = primitive.Draw.Geometry.Mesh && primitive.Material;
		if (visibility[index] == RenderMaterialClassification::Rejected || !bDrawable)
		{
			continue;
		}

		const auto group = primitive.InstanceGroupIndex;
		if (group != kInvalidSceneMeshInstanceGroupIndex)
		{
			if (group >= instanceGroupCount)
			{
				continue;
			}
			m_groupItems[group].push_back(index);
		}
		m_candidates.push_back(index);
	}
}

void MeshInstanceBatchBuilder::Build(
	std::span<const PreparedRenderPrimitive> primitives,
	std::span<const RenderMaterialClassification> visibility,
	std::span<const SceneMeshInstanceGroupKind> instanceGroups,
	MeshInstanceBatchBuildResult& result)
{
	result.RasterInstanceSlots.clear();
	result.Batches.clear();
	CollectCandidates(primitives, visibility, instanceGroups.size());

	const auto keyFor = [&](std::size_t index) { return MakeBatchKey(primitives[index], visibility[index]); };
	for (std::size_t group = 0; group < instanceGroups.size(); ++group)
	{
		const auto& items = m_groupItems[group];
		if (instanceGroups[group] == SceneMeshInstanceGroupKind::None || items.size() < 2)
		{
			continue;
		}

		const auto key = keyFor(items.front());
		const bool bCompatible = std::all_of(items.begin() + 1, items.end(), [&](std::size_t index) { return keyFor(index) == key; });
		if (bCompatible)
		{
			AppendBatch(primitives, items, result);
			m_preservedGroups[group] = true;
		}
	}

	std::erase_if(m_candidates, [&](std::size_t index)
	{
		const auto group = primitives[index].InstanceGroupIndex;
		return group != kInvalidSceneMeshInstanceGroupIndex && m_preservedGroups[group];
	});
	std::stable_sort(m_candidates.begin(), m_candidates.end(), [&](std::size_t left, std::size_t right)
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
