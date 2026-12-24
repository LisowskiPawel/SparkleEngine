#include "RHI/Public/Config/DepthConvention.h"

using namespace DirectX;

XMMATRIX DepthConvention::CreatePerspectiveFovLH(float fovY, float aspect, float nearZ, float farZ) noexcept
{
	float sinFov, cosFov;
	XMScalarSinCos(&sinFov, &cosFov, 0.5f * fovY);

	const float height = cosFov / sinFov;
	const float width = height / aspect;

	const float fRange = nearZ / (nearZ - farZ);

	XMMATRIX m;
	m.r[0] = XMVectorSet(width, 0.0f, 0.0f, 0.0f);
	m.r[1] = XMVectorSet(0.0f, height, 0.0f, 0.0f);
	m.r[2] = XMVectorSet(0.0f, 0.0f, fRange, 1.0f);
	m.r[3] = XMVectorSet(0.0f, 0.0f, -fRange * farZ, 0.0f);
	return m;
}

XMMATRIX DepthConvention::CreateOrthographicOffCenterLH(float left, float right, float bottom, float top, float nearZ, float farZ) noexcept
{
	return XMMatrixOrthographicOffCenterLH(left, right, bottom, top, farZ, nearZ);
}
