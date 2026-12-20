#include "View/RenderViewPreparation.h"

#include "Scene/Preparation/PreparedRenderScene.h"
#include "View/RenderView.h"

#include <TaskScheduler.h>
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

RenderViewPreparation::RenderViewPreparation(enki::TaskScheduler* scheduler) noexcept :
	m_scheduler(scheduler)
{
}

void RenderViewPreparation::Prepare(const PreparedRenderScene& preparedScene, std::span<const SceneMeshInstanceGroupKind> instanceGroupKinds, RenderView& view)
{
	try
	{
		BeginPreparation(preparedScene, view);
		ExecuteVisibility();
		BuildMeshBatches(preparedScene, instanceGroupKinds, view);
		BuildRenderViewWorkload(preparedScene, view);
	}
	catch (...)
	{
		ReleaseInputViews();
		throw;
	}
	ReleaseInputViews();
}

void RenderViewPreparation::BeginPreparation(const PreparedRenderScene& preparedScene, RenderView& view)
{
	m_run.Scene = &preparedScene;
	m_run.View = &view;
	m_run.Items.resize(preparedScene.primitives.size());
}

void RenderViewPreparation::ExecuteVisibility()
{
	const auto size = m_run.Items.size();
	if (size > (std::numeric_limits<std::uint32_t>::max)())
	{
		throw std::length_error("Visibility range exceeds native indexing.");
	}
	const auto count = static_cast<std::uint32_t>(size);
	if (!m_scheduler || count <= 128)
	{
		EvaluateRenderViewVisibility(m_run, 0, count);
		return;
	}
	const auto grain = (std::max)(64u, 1u + (count - 1) / 8u);
	const auto partitions = 1u + (count - 1) / grain;
	enki::TaskSet task(partitions,
	                   [this, count, grain](enki::TaskSetPartition range, std::uint32_t) noexcept
	                   {
		                   const auto begin = static_cast<std::uint32_t>((std::min)(std::uint64_t{range.start} * grain, std::uint64_t{count}));
		                   const auto end = static_cast<std::uint32_t>((std::min)(std::uint64_t{range.end} * grain, std::uint64_t{count}));
		                   EvaluateRenderViewVisibility(m_run, begin, end);
	                   });
	m_scheduler->AddTaskSetToPipe(&task);
	m_scheduler->WaitforTask(&task);
}

void RenderViewPreparation::BuildMeshBatches(const PreparedRenderScene& preparedScene, std::span<const SceneMeshInstanceGroupKind> instanceGroupKinds, RenderView& view)
{
	m_batchResult.RasterInstanceIndices = std::move(view.rasterPrimitiveIndices);
	m_batchResult.Batches = std::move(view.meshInstanceBatches);

	m_batchBuilder.Build(m_run.Items, preparedScene.primitives, instanceGroupKinds, m_batchResult);

	view.rasterPrimitiveIndices = std::move(m_batchResult.RasterInstanceIndices);
	view.meshInstanceBatches = std::move(m_batchResult.Batches);
}

void RenderViewPreparation::ReleaseInputViews() noexcept
{
	m_run.Scene = nullptr;
	m_run.View = nullptr;
}
