#pragma once

#include "View/MeshInstanceBatch.h"

#include <span>
#include <vector>

struct PreparedRenderPrimitive;

class MeshInstanceBatchBuilder final
{
public:
	void Build(
		std::span<const PreparedRenderPrimitive> primitives,
		std::span<const RenderPrimitiveViewRelevance> visibility,
		MeshInstanceBatchBuildResult& result);

private:
	void CollectCandidates(std::span<const PreparedRenderPrimitive> primitives, std::span<const RenderPrimitiveViewRelevance> visibility);

	std::vector<std::size_t> m_candidates;
};
