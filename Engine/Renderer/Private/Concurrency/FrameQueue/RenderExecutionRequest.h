#pragma once

#include "Renderer/Public/UI/UiRenderPacket.h"
#include "Rendering/RenderFrameSubmission.h"

#include <chrono>

struct RenderExecutionRequest final
{
	RenderFrameSubmission Submission;
	std::chrono::duration<double> UnscaledDelta{};
	UiRenderPacket Ui;
};
