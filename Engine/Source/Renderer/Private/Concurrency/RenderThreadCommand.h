#pragma once

#include "Core/Public/Console/CVarControl.h"
#include "Renderer/Public/Settings/EngineRenderingSettings.h"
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

struct RenderSettingsChangedCommand final
{
	EngineRenderingSettingsState Settings;
};

struct RenderCVarCommand final
{
	CVarControlRequest Request;
	std::promise<CVarControlResult> Completion;
};

struct RenderSettingsCaptureCommand final
{
	std::promise<EngineRenderingSettingsState> Completion;
};

#if SPARKLE_WITH_EXTERNAL_CAPTURE
struct RenderExternalCaptureCommand final
{
	std::uint64_t RequestId = 0;
};
#endif

// Each command owns the values it hands to the render thread.
using RenderThreadCommand = std::variant<
	RenderFrameCommand,
	RenderResizeCommand,
	RenderViewportCommand,
	RenderReloadShadersCommand,
	RenderCaptureCommand,
	RenderSettingsChangedCommand,
	RenderCVarCommand,
	RenderSettingsCaptureCommand
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	,
	RenderExternalCaptureCommand
	#endif
>;
