#pragma once

#include "View/MeshInstanceBatchBuilder.h"

#include <span>
#include <vector>

namespace enki
{
	class TaskScheduler;
}

struct Frustum;
struct PreparedRenderScene;
struct RenderView;

class RenderViewPreparation final
{
public:
	explicit RenderViewPreparation(enki::TaskScheduler* scheduler) noexcept;
	void Prepare(const PreparedRenderScene& preparedScene, std::span<const SceneMeshInstanceGroupKind> instanceGroupKinds, RenderView& view);

private:
	void ExecuteVisibility(const Frustum& frustum, std::span<const PreparedRenderPrimitive> primitives);

	enki::TaskScheduler* m_scheduler = nullptr;
	std::vector<RenderMaterialClassification> m_visibility;
	MeshInstanceBatchBuilder m_batchBuilder;
};
