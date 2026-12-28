// Translates the renderer's view and temporal conventions into Streamline's.

#include "PCH.h"
#include "Integrations/NVIDIA/Streamline/StreamlineViewConstants.h"

#include "View/RenderView.h"

#include <cmath>

sl::float4x4 ToStreamlineMatrix(const DirectX::XMFLOAT4X4& source)
{
	sl::float4x4 matrix{};
	for (std::uint32_t row = 0; row < 4; ++row)
	{
		matrix[row] = sl::float4{source.m[row][0], source.m[row][1], source.m[row][2], source.m[row][3]};
	}
	return matrix;
}

static sl::float4x4 StoreMatrix(DirectX::FXMMATRIX source)
{
	DirectX::XMFLOAT4X4 stored{};
	DirectX::XMStoreFloat4x4(&stored, source);
	return ToStreamlineMatrix(stored);
}

static sl::float3 GetMatrixRow(const DirectX::XMFLOAT4X4& matrix, std::size_t row)
{
	return sl::float3{matrix.m[row][0], matrix.m[row][1], matrix.m[row][2]};
}

static DirectX::XMMATRIX InvertProjection(const ViewCameraUniformData& camera)
{
	return DirectX::XMMatrixInverse(nullptr, DirectX::XMLoadFloat4x4(&camera.ProjectionMTX));
}

static void SetReprojection(sl::Constants& constants, const ViewCameraUniformData& camera, const ViewTemporalUniformData& temporal)
{
	DirectX::XMMATRIX clipToPrevClip = DirectX::XMMatrixIdentity();
	if (temporal.HistoryValid != 0u)
	{
		const DirectX::XMMATRIX clipToView = InvertProjection(camera);
		const DirectX::XMMATRIX viewToWorld = DirectX::XMLoadFloat4x4(&camera.InvViewMTX);
		const DirectX::XMMATRIX previousWorldToClip = DirectX::XMLoadFloat4x4(&temporal.PreviousWorldToClipMatrix);
		clipToPrevClip = DirectX::XMMatrixMultiply(DirectX::XMMatrixMultiply(clipToView, viewToWorld), previousWorldToClip);
	}
	constants.clipToPrevClip = StoreMatrix(clipToPrevClip);
	constants.prevClipToClip = StoreMatrix(DirectX::XMMatrixInverse(nullptr, clipToPrevClip));
	constants.reset = temporal.HistoryValid == 0u ? sl::Boolean::eTrue : sl::Boolean::eFalse;
}

static void SetCamera(sl::Constants& constants, const ViewCameraUniformData& camera)
{
	const DirectX::XMFLOAT4X4& projection = camera.ProjectionMTX;
	constants.cameraViewToClip = ToStreamlineMatrix(projection);
	constants.clipToCameraView = StoreMatrix(InvertProjection(camera));
	constants.clipToLensClip = StoreMatrix(DirectX::XMMatrixIdentity());
	constants.cameraPinholeOffset = sl::float2{0.0f, 0.0f};
	constants.cameraRight = GetMatrixRow(camera.InvViewMTX, 0u);
	constants.cameraUp = GetMatrixRow(camera.InvViewMTX, 1u);
	constants.cameraFwd = GetMatrixRow(camera.InvViewMTX, 2u);
	constants.cameraPos = GetMatrixRow(camera.InvViewMTX, 3u);
	constants.cameraNear = camera.NearZ;
	constants.cameraFar = camera.FarZ;
	constants.cameraFOV = 2.0f * std::atan(1.0f / projection._22);
	constants.cameraAspectRatio = projection._22 / projection._11;
	constants.orthographicProjection = projection._44 != 0.0f ? sl::Boolean::eTrue : sl::Boolean::eFalse;
	// Device depth is reversed.
	constants.depthInverted = sl::Boolean::eTrue;
}

sl::Constants BuildStreamlineViewConstants(const RenderView& view, DirectX::XMFLOAT2 jitterNdc)
{
	const auto width = static_cast<float>(view.renderExtent.Width);
	const auto height = static_cast<float>(view.renderExtent.Height);

	sl::Constants constants{};
	SetCamera(constants, view.cameraUniform);
	SetReprojection(constants, view.cameraUniform, view.temporalUniform);
	// Streamline takes the jitter in pixels with y pointing down.
	constants.jitterOffset = sl::float2{jitterNdc.x * width * 0.5f, -jitterNdc.y * height * 0.5f};
	// The renderer stores motion vectors as current minus previous, in pixels.
	constants.mvecScale = sl::float2{-1.0f / width, -1.0f / height};
	constants.cameraMotionIncluded = sl::Boolean::eTrue;
	constants.motionVectors3D = sl::Boolean::eFalse;
	constants.motionVectorsJittered = sl::Boolean::eFalse;
	return constants;
}
