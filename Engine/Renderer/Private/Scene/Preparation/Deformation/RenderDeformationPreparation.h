#pragma once

#include "Rendering/RenderObjectId.h"

#include <DirectXMath.h>

#include <cstdint>
#include <span>
#include <vector>

struct PreparedRenderScene;
class RenderScene;

struct RenderJointMatrixCopyRange final
{
	RenderObjectId Object;
	std::uint32_t OutputOffset = 0u;
	std::span<const DirectX::XMFLOAT4X4> Current;
	std::span<const DirectX::XMFLOAT4X4> Previous;
};

void PrepareRenderDeformation(const RenderScene& scene, PreparedRenderScene& output, std::vector<RenderJointMatrixCopyRange>& ranges);
void CopyRenderJointMatrixRanges(std::span<const RenderJointMatrixCopyRange> ranges, std::span<DirectX::XMFLOAT4X4> current, std::span<DirectX::XMFLOAT4X4> previous) noexcept;
