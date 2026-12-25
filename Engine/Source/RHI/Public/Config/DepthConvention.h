#pragma once

#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Resources/RhiCompareOp.h"

#include <DirectXMath.h>

class SPARKLE_RHI_API DepthConvention
{
public:
	static constexpr float ClearDepth = 0.0f;
	static constexpr RhiCompareOp RasterComparison = RhiCompareOp::Greater;

	static DirectX::XMMATRIX CreatePerspectiveFovLH(float fovY, float aspect, float nearZ, float farZ) noexcept;
	static DirectX::XMMATRIX CreateOrthographicOffCenterLH(float left, float right, float bottom, float top, float nearZ, float farZ) noexcept;

private:
	DepthConvention() = delete;
	~DepthConvention() = delete;
};
