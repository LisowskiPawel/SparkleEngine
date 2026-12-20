#include "Scene/Preparation/RenderScenePreparationRanges.h"

#include "Scene/Preparation/RenderScenePreparationRun.h"
#include "Scene/Preparation/Deformation/RenderDeformationPreparation.h"
#include "Scene/Preparation/Geometry/RenderPrimitivePreparation.h"
#include "Scene/Preparation/Lighting/RenderLightPreparation.h"
#include <TaskScheduler.h>
#include <algorithm>
#include <array>
#include <limits>
#include <stdexcept>

enum class ScenePreparationBranch : std::uint8_t
{
	Primitives,
	Joints,
	Lights
};

struct ScenePreparationRange final : enki::ITaskSet
{
	RenderScenePreparationRun& Run;
	ScenePreparationBranch Branch;
	std::uint32_t Count = 0;
	std::uint32_t Grain = 1;

	ScenePreparationRange(RenderScenePreparationRun& run, ScenePreparationBranch branch) noexcept :
		enki::ITaskSet(0),
		Run(run),
		Branch(branch)
	{
	}

	void ExecuteRange(enki::TaskSetPartition range, std::uint32_t) noexcept override
	{
		const auto begin = static_cast<std::uint32_t>((std::min)(std::uint64_t{range.start} * Grain, std::uint64_t{Count}));
		const auto end = static_cast<std::uint32_t>((std::min)(std::uint64_t{range.end} * Grain, std::uint64_t{Count}));
		auto& run = Run;
		switch (Branch)
		{
			case ScenePreparationBranch::Primitives:
			{
				const auto inputs = std::span<const ResolvedRenderPrimitive>(run.ResolvedPrimitives).subspan(begin, end - begin);
				const auto outputs = std::span<PreparedRenderPrimitive>(run.PreparedScene.primitives).subspan(begin, end - begin);
				PrepareRenderPrimitives(inputs, outputs);
				break;
			}
			case ScenePreparationBranch::Joints:
			{
				const auto ranges = std::span<const RenderJointMatrixCopyRange>(run.Deformation.JointMatrixCopyRanges).subspan(begin, end - begin);
				CopyRenderJointMatrixRanges(ranges, run.Deformation.JointMatrices, run.Deformation.PreviousJointMatrices);
				break;
			}
			case ScenePreparationBranch::Lights:
			{
				const auto inputs = run.Lights.subspan(begin, end - begin);
				const auto outputs = std::span<PreparedRenderLight>(run.PreparedLights).subspan(begin, end - begin);
				PrepareRenderLights(inputs, outputs);
				break;
			}
		}
	}
};

void PrepareRenderSceneRanges(enki::TaskScheduler* scheduler, RenderScenePreparationRun& run)
{
	ScenePreparationRange ranges[]{
		ScenePreparationRange{run, ScenePreparationBranch::Primitives},
		ScenePreparationRange{run, ScenePreparationBranch::Joints},
		ScenePreparationRange{run, ScenePreparationBranch::Lights}
	};
	const std::array counts{run.ResolvedPrimitives.size(), run.Deformation.JointMatrixCopyRanges.size(), run.PreparedLights.size()};
	const std::array thresholds{128u, 64u, 32u};
	const std::array grains{64u, 16u, 16u};
	const std::array maximumPartitions{8u, 8u, 4u};
	for (std::size_t branch = 0; branch < std::size(ranges); ++branch)
	{
		if (counts[branch] > (std::numeric_limits<std::uint32_t>::max)())
		{
			throw std::length_error("Scene preparation range exceeds native indexing.");
		}
		const auto count = static_cast<std::uint32_t>(counts[branch]);
		ranges[branch].Count = count;
		if (!scheduler || count <= thresholds[branch])
		{
			ranges[branch].ExecuteRange({0, count}, 0);
			continue;
		}
		const auto grain = (std::max)(grains[branch], 1u + (count - 1) / maximumPartitions[branch]);
		ranges[branch].Grain = grain;
		ranges[branch].m_SetSize = 1u + (count - 1) / grain;
	}
	// The range locals own the arguments until every submitted leaf settles.
	for (auto& range : ranges)
	{
		if (range.m_SetSize != 0)
		{
			scheduler->AddTaskSetToPipe(&range);
		}
	}
	for (const auto& range : ranges)
	{
		if (range.m_SetSize != 0)
		{
			scheduler->WaitforTask(&range);
		}
	}
}
