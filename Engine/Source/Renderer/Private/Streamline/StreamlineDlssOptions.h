// Translates the renderer's upscaling settings into the options the DLSS features understand.

#pragma once

#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "Providers/UpscalerSettings.h"

#include <sl.h>
#include <sl_dlss.h>

sl::DLSSOptions BuildStreamlineDlssOptions(UpscalerQualityMode qualityMode, RenderViewportExtent outputExtent) noexcept;
bool ConfigureStreamlineDlss(sl::ViewportHandle viewport, UpscalerQualityMode qualityMode, RenderViewportExtent outputExtent) noexcept;

struct ViewCameraUniformData;

bool ConfigureStreamlineRayReconstruction(sl::ViewportHandle viewport, UpscalerQualityMode qualityMode, RenderViewportExtent outputExtent, const ViewCameraUniformData& camera) noexcept;
