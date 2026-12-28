// Groups the mesh instances a view can see into instanced draws.

#pragma once

#include "View/MeshInstanceVisibility.h"

#include <cstddef>
#include <span>
#include <vector>

struct MeshInstance;
struct RenderView;

class MeshInstanceBatchBuilder final
{
public:
	explicit MeshInstanceBatchBuilder(const TaskLanes& tasks) noexcept;

	void Build(const RenderGeometry& geometry, RenderView& view);

private:
	void BuildBlendedBatches(std::span<const MeshInstance> instances, RenderView& view);

	const TaskLanes& m_tasks;

	// Kept between frames so a frame reuses the previous frame's allocations.
	std::vector<MeshInstanceViewRelevance> m_relevance;
	std::vector<std::size_t> m_opaqueInstances;
};
