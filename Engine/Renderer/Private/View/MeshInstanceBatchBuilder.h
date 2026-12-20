#pragma once

#include "Scene/Meshes/MeshInstanceGroup.h"

#include "Rendering/RenderObjectId.h"
#include "Scene/Materials/MaterialData.h"
#include "Scene/Preparation/Geometry/RenderPrimitivePreparation.h"
#include "View/MeshInstanceBatch.h"

#include <compare>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

struct MeshRenderItem final
{
	RenderObjectId Object;
	std::uint32_t DrawIndex = 0u;
	MaterialGpuHandle Material;
	SceneMeshInstanceGroupIndex InstanceGroupIndex = kInvalidSceneMeshInstanceGroupIndex;
	RenderMaterialClassification Classification = RenderMaterialClassification::Rejected;
	std::uint32_t RenderStateKey = 0u;
	float CameraDistanceSquared = 0.0f;
};

struct MeshInstanceBatchBuildResult final
{
	std::vector<std::uint32_t> RasterInstanceIndices;
	std::vector<MeshInstanceBatch> Batches;
};

class MeshInstanceBatchBuilder final
{
public:
	MeshInstanceBatchBuilder();
	~MeshInstanceBatchBuilder() noexcept;

	MeshInstanceBatchBuilder(const MeshInstanceBatchBuilder&) = delete;
	MeshInstanceBatchBuilder& operator=(const MeshInstanceBatchBuilder&) = delete;

	void Build(
		std::span<const MeshRenderItem> renderItems,
		std::span<const PreparedRenderPrimitive> primitives,
		std::span<const SceneMeshInstanceGroupKind> instanceGroups,

		MeshInstanceBatchBuildResult& result);

private:
	struct BuildScratch;

	struct BatchKey final
	{
		RenderMaterialClassification Classification;
		std::uint32_t RenderStateKey;
		std::uint64_t MaterialGeneration;
		std::uint32_t MaterialIndex;
		GpuMeshHandle Mesh;
		std::uint32_t MaterialSlot;
		std::uint64_t SkeletonAssetId;
		SceneMeshKind MeshKind;

		auto operator<=>(const BatchKey&) const noexcept = default;
	};

	static void ResetBuild(BuildScratch& scratch, MeshInstanceBatchBuildResult& result);
	static void CollectItems(std::span<const MeshRenderItem> renderItems, std::span<const PreparedRenderPrimitive> primitives, std::size_t instanceGroupCount, BuildScratch& scratch);
	static void AppendPreservedGroups(
		std::span<const MeshRenderItem> renderItems,
		std::span<const PreparedRenderPrimitive> primitives,
		std::span<const SceneMeshInstanceGroupKind> instanceGroups,
		BuildScratch& scratch,
		MeshInstanceBatchBuildResult& result);
	static void PartitionRemainingItems(std::span<const MeshRenderItem> renderItems, BuildScratch& scratch);
	static void AppendOpaqueBatches(
		std::span<const MeshRenderItem> renderItems,
		std::span<const PreparedRenderPrimitive> primitives,

		BuildScratch& scratch,
		MeshInstanceBatchBuildResult& result);
	static void AppendTransparentBatches(std::span<const MeshRenderItem> renderItems, std::span<const PreparedRenderPrimitive> primitives, BuildScratch& scratch, MeshInstanceBatchBuildResult& result);
	static bool IsValidCandidate(const MeshRenderItem& item, std::span<const PreparedRenderPrimitive> primitives, std::size_t instanceGroupCount) noexcept;
	static BatchKey MakeBatchKey(const MeshRenderItem& item, std::span<const PreparedRenderPrimitive> primitives) noexcept;
	static bool CanShareBatch(const MeshRenderItem& lhs, const MeshRenderItem& rhs, std::span<const PreparedRenderPrimitive> primitives) noexcept;
	static bool OpaqueItemLess(const MeshRenderItem& lhs, const MeshRenderItem& rhs, std::span<const PreparedRenderPrimitive> primitives) noexcept;
	static bool TransparentItemLess(const MeshRenderItem& lhs, const MeshRenderItem& rhs) noexcept;
	static void AppendBatch(
		std::span<const MeshRenderItem> renderItems,
		std::span<const PreparedRenderPrimitive> primitives,
		std::span<const std::size_t> itemIndices,
		MeshInstanceBatchBuildResult& result);

	std::unique_ptr<BuildScratch> m_scratch;
};
