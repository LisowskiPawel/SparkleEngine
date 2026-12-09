#pragma once

#include "RHI/Public/Diagnostics/RhiExternalCapture.h"

struct ViewportFrameProducts;

// The request carries the displayed viewport generation, not an offscreen native
// device/window. Native lowering binds the existing containing host presentation.
struct RenderExternalCaptureCommand final
{
	std::uint64_t RequestId = 0;
};

void ArmExternalCapture(RhiExternalCapture& capture, const RenderExternalCaptureCommand& command, const ViewportFrameProducts& products) noexcept;

void ValidateExternalCaptureContext(RhiExternalCapture& capture, std::uint64_t currentGeneration, bool bSceneReset) noexcept;
