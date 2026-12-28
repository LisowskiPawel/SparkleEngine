// The quality mode shared by NVIDIA's DLSS features, in the form Streamline understands.

#pragma once

#include "Renderer/Public/Settings/EngineRenderingUpscalingTypes.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <sl.h>
#include <sl_dlss.h>

sl::DLSSOptions BuildStreamlineDlssOptions(UpscalerQualityMode qualityMode, RenderViewportExtent outputExtent) noexcept;
// Ray Reconstruction extends DLSS, so its own options only take effect next to these.
void SetStreamlineDlssOptions(const sl::DLSSOptions& options);
