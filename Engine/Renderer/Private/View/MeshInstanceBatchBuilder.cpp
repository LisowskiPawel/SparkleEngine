#include "View/MeshInstanceBatchBuilder.h"
#include "Debug/RendererCVars.h"
#include "ShaderData/MeshInstanceShaderData.h"

#include <algorithm>

struct MeshInstanceBatchBuilder::BuildScratch final
{
	std::vector<std::size_t> ValidItemIndices;
	std::vector<bool> ConsumedItems;
	std::vector<std::vector<std::size_t>> GroupItems;
	std::vector<std::size_t> OpaqueItems;
};

MeshInstanceBatchBuilder::MeshInstanceBatchBuilder() :
	m_scratch(std::make_unique<BuildScratch>())
{
}

MeshInstanceBatchBuilder::~MeshInstanceBatchBuilder() noexcept = default;

void MeshInstanceBatchBuilder::Build(
	std::span<const MeshRenderItem> renderItems,
	std::span<const PreparedRenderPrimitive> primitives,
	std::span<const SceneMeshInstanceGroupKind> instanceGroups,
	MeshInstanceBatchBuildResult& result)
{
	BuildScratch& scratch = *m_scratch;

	ResetBuild(scratch, result);

	CollectItems(renderItems, primitives, instanceGroups.size(), scratch);
	AppendPreservedGroups(renderItems, primitives, instanceGroups, scratch, result);
	CollectRemainingItems(scratch);
	AppendOpaqueBatches(renderItems, primitives, scratch, result);
}

void MeshInstanceBatchBuilder::ResetBuild(BuildScratch& scratch, MeshInstanceBatchBuildResult& result)
{
	result.RasterInstanceSlots.clear();
	result.Batches.clear();

	scratch.ValidItemIndices.clear();
	scratch.ConsumedItems.clear();
	for (std::vector<std::size_t>& groupItems : scratch.GroupItems)
	{
		groupItems.clear();
	}
	scratch.OpaqueItems.clear();
}

void MeshInstanceBatchBuilder::CollectItems(
	std::span<const MeshRenderItem> renderItems,
	std::span<const PreparedRenderPrimitive> primitives,
	std::size_t instanceGroupCount,
	BuildScratch& scratch)
{
	scratch.ValidItemIndices.reserve(renderItems.size());
	scratch.ConsumedItems.assign(renderItems.size(), false);
	scratch.GroupItems.resize(instanceGroupCount);
	for (std::size_t itemIndex = 0u; itemIndex < renderItems.size(); ++itemIndex)
	{
		const auto& item = renderItems[itemIndex];
		if (!IsValidCandidate(item, primitives, instanceGroupCount))
		{
			continue;
		}
		scratch.ValidItemIndices.push_back(itemIndex);
		const bool bHasGroup = item.InstanceGroupIndex != kInvalidSceneMeshInstanceGroupIndex;
		if (bHasGroup)
		{
			scratch.GroupItems[item.InstanceGroupIndex].push_back(itemIndex);
		}
	}
}

void MeshInstanceBatchBuilder::AppendPreservedGroups(
	std::span<const MeshRenderItem> renderItems,
	std::span<const PreparedRenderPrimitive> primitives,
	std::span<const SceneMeshInstanceGroupKind> instanceGroups,
	BuildScratch& scratch,
	MeshInstanceBatchBuildResult& result)
{
	for (std::size_t groupIndex = 0u; groupIndex < instanceGroups.size(); ++groupIndex)
	{
		const auto kind = instanceGroups[groupIndex];
		const auto& items = scratch.GroupItems[groupIndex];
		if (kind == SceneMeshInstanceGroupKind::None || items.size() < 2u)
		{
			continue;
		}

		const bool bCompatible = std::all_of(
			items.begin() + 1u,
			items.end(),
			[&renderItems, &primitives, &items](std::size_t itemIndex) { return CanShareBatch(renderItems[items.front()], renderItems[itemIndex], primitives); });

		if (!bCompatible)
		{
			continue;
		}

		AppendBatch(renderItems, primitives, items, result);
		for (const std::size_t itemIndex : items)
		{
			scratch.ConsumedItems[itemIndex] = true;
		}
	}
}

void MeshInstanceBatchBuilder::CollectRemainingItems(BuildScratch& scratch)
{
	scratch.OpaqueItems.reserve(scratch.ValidItemIndices.size());

	for (const std::size_t itemIndex : scratch.ValidItemIndices)
	{
		if (scratch.ConsumedItems[itemIndex])
		{
			continue;
		}

		scratch.OpaqueItems.push_back(itemIndex);
	}
}

void MeshInstanceBatchBuilder::AppendOpaqueBatches(
	std::span<const MeshRenderItem> renderItems,
	std::span<const PreparedRenderPrimitive> primitives,
	BuildScratch& scratch,
	MeshInstanceBatchBuildResult& result)
{
	std::stable_sort(
		scratch.OpaqueItems.begin(),
		scratch.OpaqueItems.end(),
		[&renderItems, &primitives](std::size_t lhs, std::size_t rhs) { return OpaqueItemLess(renderItems[lhs], renderItems[rhs], primitives); });

	const bool bEnableAutoBatching = CVarRendererMeshAutoBatching.Get();
	for (std::size_t begin = 0u; begin < scratch.OpaqueItems.size();)
	{
		std::size_t end = begin + 1u;
		if (bEnableAutoBatching)
		{
			while (end < scratch.OpaqueItems.size() && CanShareBatch(renderItems[scratch.OpaqueItems[begin]], renderItems[scratch.OpaqueItems[end]], primitives))
			{
				++end;
			}
		}

		const std::span<const std::size_t> batchItems{scratch.OpaqueItems.data() + begin, end - begin};
		AppendBatch(renderItems, primitives, batchItems, result);
		begin = end;
	}
}

bool MeshInstanceBatchBuilder::IsValidCandidate(const MeshRenderItem& item, std::span<const PreparedRenderPrimitive> primitives, std::size_t instanceGroupCount) noexcept
{
	if (item.Classification == RenderMaterialClassification::Rejected)
	{
		return false;
	}

	if (item.DrawIndex >= primitives.size() || !primitives[item.DrawIndex].Draw.Geometry.Mesh)
	{
		return false;
	}
	if (item.InstanceGroupIndex != kInvalidSceneMeshInstanceGroupIndex && item.InstanceGroupIndex >= instanceGroupCount)
	{
		return false;
	}
	if (!item.Material)
	{
		return false;
	}
	return true;
}

MeshInstanceBatchBuilder::BatchKey MeshInstanceBatchBuilder::MakeBatchKey(const MeshRenderItem& item, std::span<const PreparedRenderPrimitive> primitives) noexcept
{
	const MeshDraw& draw = primitives[item.DrawIndex].Draw;

	return BatchKey{
		.Classification = item.Classification,
		.MaterialGeneration = item.Material.Generation,
		.MaterialIndex = item.Material.Index,
		.Mesh = draw.Geometry.Mesh,
		.MaterialSlot = draw.MaterialSlot,
		.SkeletonAssetId = draw.Skinning.SkeletonAssetId,
		.MeshKind = draw.Geometry.MeshKind
	};
}

bool MeshInstanceBatchBuilder::CanShareBatch(const MeshRenderItem& lhs, const MeshRenderItem& rhs, std::span<const PreparedRenderPrimitive> primitives) noexcept
{
	const BatchKey left = MakeBatchKey(lhs, primitives);
	const BatchKey right = MakeBatchKey(rhs, primitives);
	return left == right;
}

bool MeshInstanceBatchBuilder::OpaqueItemLess(const MeshRenderItem& lhs, const MeshRenderItem& rhs, std::span<const PreparedRenderPrimitive> primitives) noexcept
{
	const BatchKey left = MakeBatchKey(lhs, primitives);
	const BatchKey right = MakeBatchKey(rhs, primitives);
	const auto order = left <=> right;
	return order == 0 ? lhs.Object < rhs.Object : order < 0;
}

void MeshInstanceBatchBuilder::AppendBatch(
	std::span<const MeshRenderItem> renderItems,
	std::span<const PreparedRenderPrimitive> primitives,
	std::span<const std::size_t> itemIndices,
	MeshInstanceBatchBuildResult& result)
{
	if (itemIndices.empty())
	{
		return;
	}

	const std::uint32_t firstInstance = static_cast<std::uint32_t>(result.RasterInstanceSlots.size());
	const MeshDraw& firstDraw = primitives[renderItems[itemIndices.front()].DrawIndex].Draw;
	const bool bSkeletal = firstDraw.Geometry.MeshKind == SceneMeshKind::Skeletal;
	bool bSkinningReady = true;
	for (const std::size_t itemIndex : itemIndices)
	{
		const auto& primitive = primitives[renderItems[itemIndex].DrawIndex];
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
