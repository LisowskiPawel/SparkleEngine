#pragma once

#include "Scene/Meshes/MeshInstanceGroup.h"
#include "View/MeshInstanceBatch.h"

#include <cstddef>
#include <span>
#include <vector>

struct PreparedRenderPrimitive;

class MeshInstanceBatchBuilder final
{
public:
	void Build(
		std::span<const PreparedRenderPrimitive> primitives,
		std::span<const RenderMaterialClassification> visibility,
		std::span<const SceneMeshInstanceGroupKind> instanceGroups,
		MeshInstanceBatchBuildResult& result);

private:
	void CollectCandidates(
		std::span<const PreparedRenderPrimitive> primitives,
		std::span<const RenderMaterialClassification> visibility,
		std::size_t instanceGroupCount);

	std::vector<std::vector<std::size_t>> m_groupItems;
	std::vector<bool> m_preservedGroups;
	std::vector<std::size_t> m_candidates;
};
