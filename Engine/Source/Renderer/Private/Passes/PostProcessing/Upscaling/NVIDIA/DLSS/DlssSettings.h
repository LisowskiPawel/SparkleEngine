// DLSS options for Super Resolution and Ray Reconstruction.

#pragma once

#include "Passes/PostProcessing/Upscaling/UpscalingSettings.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <sl.h>
#include <sl_dlss.h>

sl::DLSSOptions GetDlssOptions(RenderViewportExtent outputExtent, UpscalerQualityMode qualityMode = GetUpscalerQualityMode()) noexcept;

// Ray Reconstruction extends DLSS, so its own options only take effect next to these.
void SetStreamlineDlssOptions(const sl::DLSSOptions& options);
