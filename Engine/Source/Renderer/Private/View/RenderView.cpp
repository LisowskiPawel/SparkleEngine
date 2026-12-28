// One view of the scene as a frame renders it: its camera, the area it draws into and the mesh instances it shows.

#include "View/RenderView.h"

#include "Core/Public/Math/WorldCoordinateSystem.h"
#include "GameFramework/Public/Rendering/RenderViewCameraData.h"
#include "Passes/PostProcessing/Upscaling/UpscalingPasses.h"

// Reed, "Depth Precision Visualized" (2015): a projection built with its clip planes exchanged maps the near plane to
// one and the far plane to zero, which spends floating-point depth precision where distant surfaces need it.
static DirectX::XMMATRIX BuildViewToClipMatrix(const RenderViewCameraData& camera, float aspectRatio) noexcept
{
	const bool bIsOrthographic = camera.ProjectionKind == CameraProjectionKind::Orthographic;
	if (bIsOrthographic)
	{
		const float halfHeight = camera.OrthographicHeightMeters * 0.5f;
		const float halfWidth = halfHeight * aspectRatio;
		auto viewToClipMatrix = DirectX::XMMatrixOrthographicOffCenterLH(-halfWidth, halfWidth, -halfHeight, halfHeight, camera.FarZ, camera.NearZ);
		return viewToClipMatrix;
	}

	const float fovYRadians = DirectX::XMConvertToRadians(camera.FovYDegrees);
	auto viewToClipMatrix = DirectX::XMMatrixPerspectiveFovLH(fovYRadians, aspectRatio, camera.FarZ, camera.NearZ);
	return viewToClipMatrix;
}

static ViewCameraUniformData BuildCameraUniform(const RenderViewCameraData& camera, RenderViewportExtent projectionExtent) noexcept
{
	const float projectionWidth = static_cast<float>(projectionExtent.Width);
	const float projectionHeight = static_cast<float>(projectionExtent.Height);

	const DirectX::XMVECTOR worldPosition = DirectX::XMLoadFloat3(&camera.WorldPosition);
	const DirectX::XMVECTOR worldDirection = DirectX::XMLoadFloat3(&camera.WorldDirection);
	const DirectX::XMVECTOR worldTarget = DirectX::XMVectorAdd(worldPosition, worldDirection);
	const DirectX::XMVECTOR worldUp = DirectX::XMLoadFloat3(&WorldCoordinates::kUp);
	const DirectX::XMMATRIX worldToView = DirectX::XMMatrixLookAtLH(worldPosition, worldTarget, worldUp);
	const DirectX::XMMATRIX viewToClip = BuildViewToClipMatrix(camera, projectionWidth / projectionHeight);
	const DirectX::XMMATRIX worldToClip = DirectX::XMMatrixMultiply(worldToView, viewToClip);
	const DirectX::XMMATRIX viewToWorld = DirectX::XMMatrixInverse(nullptr, worldToView);

	ViewCameraUniformData uniform{.NearZ = camera.NearZ, .FarZ = camera.FarZ};
	DirectX::XMStoreFloat4x4(&uniform.WorldToViewMatrix, worldToView);
	DirectX::XMStoreFloat4x4(&uniform.ViewToClipMatrix, viewToClip);
	DirectX::XMStoreFloat4x4(&uniform.WorldToClipMatrix, worldToClip);
	DirectX::XMStoreFloat4x4(&uniform.ViewToWorldMatrix, viewToWorld);
	return uniform;
}

void BuildRenderView(RenderView& view, const RenderViewCameraData& camera, const ViewportRenderRequest& request, RenderViewportExtent outputExtent)
{
	const RenderViewportExtent renderExtent = ResolveRenderExtent(request.ViewMode, outputExtent);
	const float renderWidth = static_cast<float>(renderExtent.Width);
	const float renderHeight = static_cast<float>(renderExtent.Height);
	const float outputWidth = static_cast<float>(outputExtent.Width);
	const float upscalerMipBias = GetUpscalerMipBias(request.ViewMode, renderWidth / outputWidth);

	view.ViewMode = request.ViewMode;
	view.RenderExtent = renderExtent;
	view.OutputExtent = outputExtent;
	view.ExposureOverrides = request.Exposure;
	view.Viewport = {.X = 0.0f, .Y = 0.0f, .Width = static_cast<float>(renderExtent.Width), .Height = static_cast<float>(renderExtent.Height), .MinDepth = 0.0f, .MaxDepth = 1.0f};
	view.ScissorRect = {.Left = 0, .Top = 0, .Right = static_cast<std::int32_t>(renderExtent.Width), .Bottom = static_cast<std::int32_t>(renderExtent.Height)};
	view.Uniform = {
		.ViewportSize = {renderWidth, renderHeight},
		.ViewportSizeInv = {1.0f / renderWidth, 1.0f / renderHeight},
		.RenderViewModeIndex = static_cast<std::uint32_t>(request.ViewMode),
		.TextureMipBias = upscalerMipBias};

	// An editor viewport keeps the proportions of its own panel even when the frame is rendered at another size.
	view.CameraUniform = BuildCameraUniform(camera, request.Extent.IsValid() ? request.Extent : outputExtent);
}
