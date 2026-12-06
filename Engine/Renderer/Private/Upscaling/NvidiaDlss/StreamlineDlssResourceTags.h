#pragma once

#include "Upscaling/UpscalerProvider.h"

#include <sl.h>

sl::Result TagDlssResourcesForFrame(const sl::FrameToken& frameToken, sl::ViewportHandle viewport, const UpscalerEvaluationDesc& evaluation) noexcept;
