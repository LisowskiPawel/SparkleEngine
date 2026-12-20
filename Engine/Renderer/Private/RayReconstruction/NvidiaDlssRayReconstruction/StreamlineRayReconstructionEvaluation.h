#pragma once

#include "Providers/ImageProviderFrameInput.h"
#include "Upscaling/UpscalerSettings.h"

#include <sl.h>

class StreamlineFrameResources;

bool EvaluateStreamlineRayReconstructionFrame(
	const ImageProviderFrameInput& frameInput,
	EUpscalerQualityMode qualityMode,
	sl::ViewportHandle viewport,
	const StreamlineFrameResources& resources,
	RenderViewportExtent outputExtent);
