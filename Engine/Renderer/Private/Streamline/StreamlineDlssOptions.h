#pragma once

#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "Upscaling/UpscalerSettings.h"

#include <sl.h>
#include <sl_dlss.h>

sl::DLSSMode ToStreamlineDlssMode(EUpscalerQualityMode mode) noexcept;
sl::DLSSOptions BuildStreamlineDlssOptions(EUpscalerQualityMode qualityMode, RenderViewportExtent outputExtent) noexcept;
bool ConfigureStreamlineDlss(sl::ViewportHandle viewport, EUpscalerQualityMode qualityMode, RenderViewportExtent outputExtent) noexcept;

struct ViewCameraUniformData;

bool ConfigureStreamlineRayReconstruction(sl::ViewportHandle viewport, EUpscalerQualityMode qualityMode, RenderViewportExtent outputExtent, const ViewCameraUniformData& camera) noexcept;
