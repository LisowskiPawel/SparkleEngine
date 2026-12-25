// The work the game thread can hand to the render thread; each piece carries everything it needs across the thread boundary.

#pragma once

#include "Core/Public/Console/CVarControl.h"
#include "Renderer/Public/UI/UiRenderPacket.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "RHI/Public/Capture/RhiCaptureService.h"

#include <chrono>
#include <cstdint>
#include <future>
#include <variant>

struct RenderFrameCommand final
{
	RenderFrameSubmission Submission;
	std::chrono::duration<double> UnscaledDelta{};
	UiRenderPacket Ui;
};

struct RenderResizeCommand final
{
	RenderViewportExtent Extent;
	bool bMinimized = false;
};

struct RenderViewportCommand final
{
	ViewportRenderRequest Request;
};

struct RenderReloadShadersCommand final
{
	std::promise<void> Completion;
};

struct RenderCaptureCommand final
{
	std::promise<RhiCaptureReadback> Completion;
};

struct RenderCVarCommand final
{
	CVarControlRequest Request;
	std::promise<CVarControlResult> Completion;
};

#if SPARKLE_WITH_EXTERNAL_CAPTURE
struct RenderExternalCaptureCommand final
{
	std::uint64_t RequestId = 0;
};
#endif

using RenderThreadCommand = std::variant<
	RenderFrameCommand,
	RenderResizeCommand,
	RenderViewportCommand,
	RenderReloadShadersCommand,
	RenderCaptureCommand,
	RenderCVarCommand
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	,
	RenderExternalCaptureCommand
	#endif
>;
