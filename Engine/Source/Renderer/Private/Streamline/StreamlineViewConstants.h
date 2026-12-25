// Translates the renderer's view and temporal conventions into Streamline's.

#pragma once

#include "Providers/ImageProviderFrameInput.h"

#include <sl.h>

void FillStreamlineViewConstants(sl::Constants& constants, const ImageProviderFrameInput& input);
sl::float4x4 ToStreamlineMatrix(const DirectX::XMFLOAT4X4& source);
