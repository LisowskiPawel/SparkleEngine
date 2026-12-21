#include "Scene/Preparation/RenderScenePreparationRanges.h"

#include "Scene/Preparation/RenderScenePreparationRun.h"
#include "Scene/Preparation/PreparedRenderScene.h"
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
	PreparedRenderScene& Output;
	std::span<const RenderLightData> Lights;
	ScenePreparationBranch Branch;
	std::uint32_t Count = 0;
	std::uint32_t Grain = 1;

	ScenePreparationRange(RenderScenePreparationRun& run, PreparedRenderScene& output, std::span<const RenderLightData> lights, ScenePreparationBranch branch) noexcept :
		enki::ITaskSet(0),
		Run(run),
		Output(output),
		Lights(lights),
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
				PrepareRenderPrimitiveBounds(std::span(Output.primitives).subspan(begin, end - begin));
				break;
			}
			case ScenePreparationBranch::Joints:
			{
				const auto ranges = std::span(run.JointMatrixCopyRanges).subspan(begin, end - begin);
				CopyRenderJointMatrixRanges(ranges, Output.jointMatrices, Output.previousJointMatrices);
				break;
			}
			case ScenePreparationBranch::Lights:
			{
				const auto inputs = Lights.subspan(begin, end - begin);
				const auto outputs = std::span<PreparedRenderLight>(run.PreparedLights).subspan(begin, end - begin);
				PrepareRenderLights(inputs, outputs);
				break;
			}
		}
	}
};

void PrepareRenderSceneRanges(enki::TaskScheduler* scheduler, std::span<const RenderLightData> lights, RenderScenePreparationRun& run, PreparedRenderScene& output)
{
	ScenePreparationRange ranges[]{
		ScenePreparationRange{run, output, lights, ScenePreparationBranch::Primitives},
		ScenePreparationRange{run, output, lights, ScenePreparationBranch::Joints},
		ScenePreparationRange{run, output, lights, ScenePreparationBranch::Lights}
	};
	const std::array counts{output.primitives.size(), run.JointMatrixCopyRanges.size(), lights.size()};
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
