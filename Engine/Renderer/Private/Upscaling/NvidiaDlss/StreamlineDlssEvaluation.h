#pragma once

#include "Providers/ImageProviderFrameInput.h"
#include "Upscaling/UpscalerSettings.h"

#include <sl.h>

class StreamlineFrameResources;

RenderViewportExtent QueryStreamlineDlssOptimalRenderExtent(RenderViewportExtent outputExtent, EUpscalerQualityMode qualityMode) noexcept;
bool EvaluateStreamlineDlssFrame(const ImageProviderFrameInput& frameInput, EUpscalerQualityMode qualityMode, sl::ViewportHandle viewport, const StreamlineFrameResources& resources,
                                 RenderViewportExtent outputExtent);
