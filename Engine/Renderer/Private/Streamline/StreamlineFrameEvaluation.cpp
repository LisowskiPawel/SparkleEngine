#include "../PCH.h"
#include "Streamline/StreamlineFrameEvaluation.h"

#include "Providers/ImageProviderFrameInput.h"
#include "Streamline/StreamlineResourceInterop.h"
#include "Streamline/StreamlineViewConstants.h"

#include <atomic>
#include <cassert>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_streamlineFrameEvaluationLogger, "Renderer.Streamline.Evaluation");

StreamlineFrameEvaluation::StreamlineFrameEvaluation(sl::ViewportHandle viewport, const StreamlineFrameResources& resources) noexcept :
	m_resources(resources),
	m_viewport(viewport),
	m_commandBuffer(static_cast<sl::CommandBuffer*>(resources.GetCommandList().Value))
{
}

bool StreamlineFrameEvaluation::AcquireFrameToken(std::uint64_t frameId) noexcept
{
	const std::uint32_t streamlineFrameIndex = static_cast<std::uint32_t>(frameId);
	if (m_commandBuffer == nullptr)
	{
		SPDLOG_LOGGER_ERROR(g_streamlineFrameEvaluationLogger, "Streamline has no command list for frame {}.", frameId);
		return false;
	}
	const sl::Result result = slGetNewFrameToken(m_frameToken, &streamlineFrameIndex);
	if (result != sl::Result::eOk || m_frameToken == nullptr)
	{
		SPDLOG_LOGGER_ERROR(g_streamlineFrameEvaluationLogger, "Streamline could not acquire the token for frame {}. SDK result {}.", frameId, static_cast<int>(result));
		return false;
	}
	return true;
}

sl::Result StreamlineFrameEvaluation::SetViewConstants(const ImageProviderFrameInput& frameInput) const noexcept
{
	sl::Constants constants{};

	FillStreamlineViewConstants(
		constants,
		StreamlineViewConstantsInput{
			.Camera = frameInput.Camera,
			.Temporal = frameInput.Temporal,
			.RenderExtent = frameInput.RenderExtent,
			.bMotionVectorsCurrentMinusPrevious = true,
			.bReversedDeviceDepth = true,
			.bResetRequested = frameInput.bResetHistory
		});

	return slSetConstants(constants, *m_frameToken, m_viewport);
}

bool StreamlineFrameEvaluation::Evaluate(sl::Feature feature, const ImageProviderFrameInput& frameInput) noexcept
{
	assert(m_frameToken != nullptr && "Acquire a Streamline frame token before evaluation.");
	const sl::Result constants = SetViewConstants(frameInput);
	if (constants != sl::Result::eOk)
	{
		SPDLOG_LOGGER_ERROR(g_streamlineFrameEvaluationLogger, "Streamline rejected the view constants for frame {}. SDK result {}.", frameInput.FrameId, static_cast<int>(constants));
		return false;
	}
	const sl::Result tags = m_resources.TagForFrame(*m_frameToken, m_viewport);
	if (tags != sl::Result::eOk)
	{
		SPDLOG_LOGGER_ERROR(g_streamlineFrameEvaluationLogger, "Streamline rejected the resource tags for frame {}. SDK result {}.", frameInput.FrameId, static_cast<int>(tags));
		return false;
	}

	const sl::BaseStructure* inputs[] = {&m_viewport};
	const sl::Result evaluated = slEvaluateFeature(feature, *m_frameToken, inputs, static_cast<std::uint32_t>(std::size(inputs)), m_commandBuffer);
	// Streamline reports budget pressure after successful feature evaluation.
	if (evaluated == sl::Result::eWarnOutOfVRAM)
	{
		static std::atomic_bool bReportedBudgetWarning{false};
		if (!bReportedBudgetWarning.exchange(true, std::memory_order_relaxed))
		{
			SPDLOG_LOGGER_WARN(g_streamlineFrameEvaluationLogger, "Streamline recorded feature {} for frame {} while over the GPU memory budget.", feature, frameInput.FrameId);
		}
		return true;
	}
	if (evaluated != sl::Result::eOk)
	{
		SPDLOG_LOGGER_ERROR(g_streamlineFrameEvaluationLogger, "Streamline rejected feature {} for frame {}. SDK result {}.", feature, frameInput.FrameId, static_cast<int>(evaluated));
	}
	return evaluated == sl::Result::eOk;
}
