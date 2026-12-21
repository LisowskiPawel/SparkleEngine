#include "View/RenderViewPreparation.h"

#include "Scene/Preparation/PreparedRenderScene.h"
#include "View/RenderView.h"
#include "View/RenderViewVisibility.h"

#include <TaskScheduler.h>
#include <algorithm>
#include <limits>
#include <stdexcept>

RenderViewPreparation::RenderViewPreparation(enki::TaskScheduler* scheduler) noexcept :
	m_scheduler(scheduler)
{
}

void RenderViewPreparation::Prepare(const PreparedRenderScene& preparedScene, std::span<const SceneMeshInstanceGroupKind> instanceGroupKinds, RenderView& view)
{
	const auto primitives = std::span(preparedScene.primitives);
	m_visibility.resize(primitives.size());
	ExecuteVisibility(view.frustum, primitives);
	m_batchBuilder.Build(primitives, m_visibility, instanceGroupKinds, view.meshBatches);
}

void RenderViewPreparation::ExecuteVisibility(const Frustum& frustum, std::span<const PreparedRenderPrimitive> primitives)
{
	if (primitives.size() > (std::numeric_limits<std::uint32_t>::max)())
	{
		throw std::length_error("Visibility range exceeds native indexing.");
	}
	const auto count = static_cast<std::uint32_t>(primitives.size());
	const auto visibility = std::span(m_visibility);
	if (!m_scheduler || count <= 128)
	{
		EvaluateRenderViewVisibility(frustum, primitives, visibility);
		return;
	}

	const auto grain = (std::max)(64u, 1u + (count - 1) / 8u);
	const auto partitions = 1u + (count - 1) / grain;
	enki::TaskSet task(partitions,
	                   [&frustum, primitives, visibility, count, grain](enki::TaskSetPartition range, std::uint32_t) noexcept
	                   {
		                   const auto begin = static_cast<std::uint32_t>((std::min)(std::uint64_t{range.start} * grain, std::uint64_t{count}));
		                   const auto end = static_cast<std::uint32_t>((std::min)(std::uint64_t{range.end} * grain, std::uint64_t{count}));
		                   EvaluateRenderViewVisibility(frustum, primitives.subspan(begin, end - begin), visibility.subspan(begin, end - begin));
	                   });
	m_scheduler->AddTaskSetToPipe(&task);
	m_scheduler->WaitforTask(&task);
}
