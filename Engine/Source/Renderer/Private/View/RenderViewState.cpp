// What a view keeps from its previous frame, and whether the next frame may continue from it.

#include "View/RenderViewState.h"

#include "View/RenderView.h"

#include <cmath>

// Depth from the previous frame can only be read with the kind of projection and the clip planes it was written with. A lens
// that zooms keeps its history: the previous projection is part of the motion vectors, and Streamline asks for a reset only
// when the previous frame has no connection to the current one (Streamline Programming Guide, sl::Constants::reset).
static bool HasDepthEncodingChange(const RenderViewCameraData& previous, const RenderViewCameraData& current) noexcept
{
	constexpr float tolerance = 1.0e-6f;
	const bool bClipPlanesChanged = std::abs(previous.NearZ - current.NearZ) > tolerance || std::abs(previous.FarZ - current.FarZ) > tolerance;
	return previous.ProjectionKind != current.ProjectionKind || bClipPlanesChanged;
}

// A camera that jumps this far in one frame shows a different image, so the accumulated history no longer describes it.
static bool IsLargeCameraMovement(const RenderViewCameraData& previous, const RenderViewCameraData& current) noexcept
{
	constexpr float cutPositionDeltaMeters = 5.0f;
	constexpr float cutDirectionCosine = 0.8660254f;

	const DirectX::XMVECTOR previousPosition = DirectX::XMLoadFloat3(&previous.Position);
	const DirectX::XMVECTOR currentPosition = DirectX::XMLoadFloat3(&current.Position);
	const DirectX::XMVECTOR positionDelta = DirectX::XMVectorSubtract(currentPosition, previousPosition);
	const float positionDeltaMeters = DirectX::XMVectorGetX(DirectX::XMVector3Length(positionDelta));

	const DirectX::XMVECTOR previousDirection = DirectX::XMVector3Normalize(DirectX::XMLoadFloat3(&previous.Direction));
	const DirectX::XMVECTOR currentDirection = DirectX::XMVector3Normalize(DirectX::XMLoadFloat3(&current.Direction));
	const float directionCosine = DirectX::XMVectorGetX(DirectX::XMVector3Dot(previousDirection, currentDirection));
	return positionDeltaMeters > cutPositionDeltaMeters || directionCosine < cutDirectionCosine;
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
static DirectX::XMFLOAT2 GenerateHaltonJitterNdc(const ViewUniformData& view, std::uint64_t frameId) noexcept
{
	const std::uint32_t sample = static_cast<std::uint32_t>(frameId) + 1u;
	const float x = RadicalInverse(sample, 2u) - 0.5f;
	const float y = RadicalInverse(sample, 3u) - 0.5f;
	return {2.0f * x * view.ViewportSizeInv.x, -2.0f * y * view.ViewportSizeInv.y};
}

void RenderViewState::BeginFrame(const ViewportRenderRequest& request, const RenderViewCameraData& camera) noexcept
{
	const bool bSameView = request.ViewportId == m_previousViewportId && request.ViewMode == m_previousMode;
	const bool bCameraCut = HasDepthEncodingChange(m_previousCamera, camera) || IsLargeCameraMovement(m_previousCamera, camera);
	m_bContinuesPreviousFrame = !m_bResetHistory && bSameView && !bCameraCut;
	if (!m_bContinuesPreviousFrame)
	{
		m_history = {};
	}

	m_bResetHistory = false;
	m_previousViewportId = request.ViewportId;
	m_previousMode = request.ViewMode;
	m_previousCamera = camera;
}

void RenderViewState::UpdateTemporal(RenderView& view, std::uint64_t frameId, bool bJittered) noexcept
{
	ViewTemporalUniformData temporal{.PreviousJitterNdc = m_previousJitterNdc};
	if (bJittered)
	{
		temporal.CurrentJitterNdc = GenerateHaltonJitterNdc(view.uniform, frameId);
	}
	if (m_bContinuesPreviousFrame)
	{
		temporal.PreviousWorldToViewMatrix = m_previousWorldToViewMatrix;
		temporal.PreviousViewToClipMatrix = m_previousViewToClipMatrix;
		temporal.PreviousWorldToClipMatrix = m_previousWorldToClipMatrix;
		temporal.HistoryValid = 1u;
	}

	view.temporalUniform = temporal;
	m_previousWorldToViewMatrix = view.cameraUniform.ViewMTX;
	m_previousViewToClipMatrix = view.cameraUniform.ProjectionMTX;
	m_previousWorldToClipMatrix = view.cameraUniform.ViewProjMTX;
	m_previousJitterNdc = temporal.CurrentJitterNdc;
}
