// What a view keeps from its previous frame, and whether the next frame may continue from it.

#include "View/RenderViewState.h"

#include "Passes/Lighting/Denoising/LightingDenoisingPasses.h"
#include "Passes/PostProcessing/Upscaling/UpscalingPasses.h"
#include "View/RenderView.h"

#include <cmath>

// Depth from the previous frame can only be read with the kind of projection and the clip planes it was written with. A lens
// that zooms keeps its history: the previous projection is part of the motion vectors, and Streamline asks for a reset only
// when the previous frame has no connection to the current one (Streamline Programming Guide, sl::Constants::reset).
static bool HasDepthEncodingChange(const RenderViewCameraData& previous, const RenderViewCameraData& current) noexcept
{
	constexpr float tolerance = 1.0e-6f;
	const bool bClipPlanesChanged = std::abs(previous.NearZ - current.NearZ) > tolerance || std::abs(previous.FarZ - current.FarZ) > tolerance;
	const bool bDepthEncodingChange = previous.ProjectionKind != current.ProjectionKind || bClipPlanesChanged;
	return bDepthEncodingChange;
}

// A camera that jumps this far in one frame shows a different image, so the accumulated history no longer describes it.
static bool IsLargeCameraMovement(const RenderViewCameraData& previous, const RenderViewCameraData& current) noexcept
{
	constexpr float cutPositionDeltaMeters = 5.0f;
	constexpr float cutDirectionCosine = 0.8660254f;

	const DirectX::XMVECTOR previousWorldPosition = DirectX::XMLoadFloat3(&previous.WorldPosition);
	const DirectX::XMVECTOR currentWorldPosition = DirectX::XMLoadFloat3(&current.WorldPosition);
	const DirectX::XMVECTOR positionDelta = DirectX::XMVectorSubtract(currentWorldPosition, previousWorldPosition);
	const auto vectorLength = DirectX::XMVector3Length(positionDelta);
	const float positionDeltaMeters = DirectX::XMVectorGetX(vectorLength);

	const auto previousWorldDirectionVector = DirectX::XMLoadFloat3(&previous.WorldDirection);
	const DirectX::XMVECTOR previousWorldDirection = DirectX::XMVector3Normalize(previousWorldDirectionVector);
	const auto currentWorldDirectionVector = DirectX::XMLoadFloat3(&current.WorldDirection);
	const DirectX::XMVECTOR currentWorldDirection = DirectX::XMVector3Normalize(currentWorldDirectionVector);
	const auto dotProduct = DirectX::XMVector3Dot(previousWorldDirection, currentWorldDirection);
	const float directionCosine = DirectX::XMVectorGetX(dotProduct);
	const bool bLargeCameraMovement = positionDeltaMeters > cutPositionDeltaMeters || directionCosine < cutDirectionCosine;
	return bLargeCameraMovement;
}

static float RadicalInverse(std::uint32_t index, std::uint32_t base) noexcept
{
	float result = 0.0f;
	float fraction = 1.0f;
	while (index != 0u)
	{
		fraction /= static_cast<float>(base);
		result += static_cast<float>(index % base) * fraction;
		index /= base;
	}

	return result;
}

// The sub-pixel offset a frame is rendered with, so a temporal resolve can accumulate detail finer than a pixel. DLSS asks
// for the Halton sequence with a minimum length (DLSS Programming Guide, section 3.7.1); one that never repeats also lets
// an average of the frames converge.
static DirectX::XMFLOAT2 GenerateHaltonNdcJitter(const ViewUniformData& view, std::uint64_t frameId) noexcept
{
	const std::uint32_t sample = static_cast<std::uint32_t>(frameId) + 1u;
	const float x = RadicalInverse(sample, 2u) - 0.5f;
	const float y = RadicalInverse(sample, 3u) - 0.5f;
	DirectX::XMFLOAT2 haltonNdcJitter = {2.0f * x * view.ViewportSizeInv.x, -2.0f * y * view.ViewportSizeInv.y};
	return haltonNdcJitter;
}

void RenderViewState::UpdateTemporal(RenderView& view, std::uint64_t viewportId, const RenderViewCameraData& camera, std::uint64_t frameId)
{
	const bool bSameView = viewportId == m_previousViewportId && view.ViewMode == m_previousMode;
	const bool bCameraCut = HasDepthEncodingChange(m_previousCamera, camera) || IsLargeCameraMovement(m_previousCamera, camera);
	const bool bCanReuseView = !m_bResetHistory && bSameView;
	const bool bContinuesPreviousFrame = bCanReuseView && !bCameraCut;

	ViewTemporalUniformData temporal{.PreviousNdcJitter = m_previousNdcJitter};
	const bool bUseJitter = UpscalerIntegratesJitter(view.ViewMode) || LightingDenoiserIntegratesJitter(view.ViewMode);
	if (bUseJitter)
	{
		temporal.CurrentNdcJitter = GenerateHaltonNdcJitter(view.Uniform, frameId);
	}

	if (bContinuesPreviousFrame)
	{
		temporal.PreviousWorldToViewMatrix = m_previousWorldToViewMatrix;
		temporal.PreviousViewToClipMatrix = m_previousViewToClipMatrix;
		temporal.PreviousWorldToClipMatrix = m_previousWorldToClipMatrix;
		temporal.HistoryValid = 1u;
	}

	view.TemporalUniform = temporal;
	m_bResetHistory = false;
	m_previousViewportId = viewportId;
	m_previousMode = view.ViewMode;
	m_previousCamera = camera;
	m_previousWorldToViewMatrix = view.CameraUniform.WorldToViewMatrix;
	m_previousViewToClipMatrix = view.CameraUniform.ViewToClipMatrix;
	m_previousWorldToClipMatrix = view.CameraUniform.WorldToClipMatrix;
	m_previousNdcJitter = temporal.CurrentNdcJitter;
}
