// The work the game thread can hand to the render thread; each piece carries everything it needs across the thread boundary.

#pragma once

#include "Core/Public/Console/ConsoleVariableControl.h"
#include "Renderer/Public/UI/UiRenderPacket.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "GameFramework/Public/Rendering/RenderFrameSubmission.h"
#include "RHI/Public/Readback/RhiTextureReadback.h"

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

// The window changed size or visibility; the swap chain reads the new extent from the window when it follows.
struct RenderResizeCommand final
{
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
	std::promise<RhiTextureReadbackResult> Completion;
};

struct RenderCVarCommand final
{
	ConsoleVariableControlRequest Request;
	std::promise<ConsoleVariableControlResult> Completion;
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
