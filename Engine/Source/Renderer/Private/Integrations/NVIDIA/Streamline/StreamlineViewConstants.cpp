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

	auto storeMatrix = ToStreamlineMatrix(stored);
	return storeMatrix;
}

static sl::float3 GetMatrixRow(const DirectX::XMFLOAT4X4& matrix, std::size_t row)
{
	auto matrixRow = sl::float3{matrix.m[row][0], matrix.m[row][1], matrix.m[row][2]};
	return matrixRow;
}

static DirectX::XMMATRIX InvertProjection(const ViewCameraUniformData& camera)
{
	const auto projectionMatrix = DirectX::XMLoadFloat4x4(&camera.ViewToClipMatrix);
	auto invertProjection = DirectX::XMMatrixInverse(nullptr, projectionMatrix);
	return invertProjection;
}

static void SetReprojection(sl::Constants& constants, const ViewCameraUniformData& camera, const ViewTemporalUniformData& temporal)
{
	DirectX::XMMATRIX clipToPrevClip = DirectX::XMMatrixIdentity();
	const bool bHasHistoryValid = temporal.HistoryValid != 0u;
	if (bHasHistoryValid)
	{
		const DirectX::XMMATRIX clipToView = InvertProjection(camera);
		const DirectX::XMMATRIX viewToWorld = DirectX::XMLoadFloat4x4(&camera.ViewToWorldMatrix);
		const DirectX::XMMATRIX previousWorldToClip = DirectX::XMLoadFloat4x4(&temporal.PreviousWorldToClipMatrix);
		const auto product = DirectX::XMMatrixMultiply(clipToView, viewToWorld);
		clipToPrevClip = DirectX::XMMatrixMultiply(product, previousWorldToClip);
	}

	constants.clipToPrevClip = StoreMatrix(clipToPrevClip);

	const auto inverse = DirectX::XMMatrixInverse(nullptr, clipToPrevClip);
	constants.prevClipToClip = StoreMatrix(inverse);
	constants.reset = temporal.HistoryValid == 0u ? sl::Boolean::eTrue : sl::Boolean::eFalse;
}

static void SetCamera(sl::Constants& constants, const ViewCameraUniformData& camera)
{
	const DirectX::XMFLOAT4X4& projection = camera.ViewToClipMatrix;
	constants.cameraViewToClip = ToStreamlineMatrix(projection);

	const auto inverseProjection = InvertProjection(camera);
	constants.clipToCameraView = StoreMatrix(inverseProjection);

	const auto identity = DirectX::XMMatrixIdentity();
	constants.clipToLensClip = StoreMatrix(identity);
	constants.cameraPinholeOffset = sl::float2{0.0f, 0.0f};
	constants.cameraRight = GetMatrixRow(camera.ViewToWorldMatrix, 0u);
	constants.cameraUp = GetMatrixRow(camera.ViewToWorldMatrix, 1u);
	constants.cameraFwd = GetMatrixRow(camera.ViewToWorldMatrix, 2u);
	constants.cameraPos = GetMatrixRow(camera.ViewToWorldMatrix, 3u);
	constants.cameraNear = camera.NearZ;
	constants.cameraFar = camera.FarZ;
	constants.cameraFOV = 2.0f * std::atan(1.0f / projection._22);
	constants.cameraAspectRatio = projection._22 / projection._11;
	constants.orthographicProjection = projection._44 != 0.0f ? sl::Boolean::eTrue : sl::Boolean::eFalse;

	// Device depth is reversed.
	constants.depthInverted = sl::Boolean::eTrue;
}

sl::Constants BuildStreamlineViewConstants(const RenderView& view, DirectX::XMFLOAT2 ndcJitter)
{
	const auto width = static_cast<float>(view.RenderExtent.Width);
	const auto height = static_cast<float>(view.RenderExtent.Height);

	sl::Constants constants{};
	SetCamera(constants, view.CameraUniform);
	SetReprojection(constants, view.CameraUniform, view.TemporalUniform);

	// Streamline takes the jitter in pixels with y pointing down.
	constants.jitterOffset = sl::float2{ndcJitter.x * width * 0.5f, -ndcJitter.y * height * 0.5f};

	// The renderer stores motion vectors as current minus previous, in pixels.
	constants.mvecScale = sl::float2{-1.0f / width, -1.0f / height};
	constants.cameraMotionIncluded = sl::Boolean::eTrue;
	constants.motionVectors3D = sl::Boolean::eFalse;
	constants.motionVectorsJittered = sl::Boolean::eFalse;
	return constants;
}
