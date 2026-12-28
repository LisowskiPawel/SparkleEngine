// Translates the renderer's view and temporal conventions into Streamline's.

#pragma once

#include <DirectXMath.h>
#include <sl.h>

struct RenderView;

sl::Constants BuildStreamlineViewConstants(const RenderView& view, DirectX::XMFLOAT2 jitterNdc);
sl::float4x4 ToStreamlineMatrix(const DirectX::XMFLOAT4X4& source);
