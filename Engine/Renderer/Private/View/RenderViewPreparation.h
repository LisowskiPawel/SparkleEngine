#pragma once

#include "View/RenderViewVisibility.h"
#include "View/MeshInstanceBatchBuilder.h"

#include <cstdint>

struct enkiTaskScheduler;
struct PreparedRenderScene;
struct RenderView;

class RenderViewPreparation final
{
public:
	explicit RenderViewPreparation(enkiTaskScheduler* scheduler) noexcept;
	void Prepare(const PreparedRenderScene& preparedScene, std::span<const SceneMeshInstanceGroupKind> instanceGroupKinds, RenderView& view);

private:
	void BeginPreparation(const PreparedRenderScene& preparedScene, RenderView& view);
	void ExecuteVisibility();
	void BuildMeshBatches(const PreparedRenderScene& preparedScene, std::span<const SceneMeshInstanceGroupKind> instanceGroupKinds, RenderView& view);
	void ReleaseInputViews() noexcept;

	enkiTaskScheduler* m_scheduler = nullptr;
	RenderViewVisibilityRun m_run;
	MeshInstanceBatchBuilder m_batchBuilder;
	MeshInstanceBatchBuildResult m_batchResult;
};
