#include "PCH.h"

#include "View/RenderViewState.h"
#include "View/RenderView.h"
#include "View/RenderViewBuilder.h"

#include "Core/Public/Math/WorldCoordinateSystem.h"
#include "View/TemporalJitter.h"

#include <cmath>

static DirectX::XMFLOAT3 NormalizeViewDirection(const DirectX::XMFLOAT3& value)
{
	const float lengthSquared = value.x * value.x + value.y * value.y + value.z * value.z;
	if (lengthSquared < 1e-8f)
	{
		return WorldCoordinates::kForward;
	}

	const float inverseLength = 1.0f / std::sqrt(lengthSquared);
	return {value.x * inverseLength, value.y * inverseLength, value.z * inverseLength};
}

class RenderViewStatePolicy final
{
public:
	static constexpr float CutPositionDeltaMeters = 5.0f;
	static constexpr float CutViewDirectionDotThreshold = 0.8660254f;
	static constexpr float CutFovDeltaDegrees = 6.0f;
};

RenderViewState::CameraPose RenderViewState::CapturePose(const RenderView& view) noexcept
{
	return CameraPose{
		.WorldToViewMatrix = view.cameraUniform.ViewMTX,
		.ViewToClipMatrix = view.cameraUniform.ProjectionMTX,
		.WorldToClipMatrix = view.cameraUniform.ViewProjMTX,
		.Position = view.camera.Position,
		.Direction = NormalizeViewDirection(view.camera.Direction),
		.ProjectionKind = view.camera.ProjectionKind,
		.FovYDegrees = view.camera.FovYDegrees,
		.NearZ = view.camera.NearZ,
		.FarZ = view.camera.FarZ,
		.OrthographicHeightMeters = view.camera.OrthographicHeightMeters
	};
}

bool RenderViewState::HasProjectionChange(const CameraPose& previousPose, const CameraPose& currentPose) noexcept
{
	constexpr float tolerance = 1.0e-6f;

	const bool bLensChanged = previousPose.ProjectionKind != currentPose.ProjectionKind || std::abs(previousPose.FovYDegrees - currentPose.FovYDegrees) > tolerance;
	const bool bClipPlanesChanged = std::abs(previousPose.NearZ - currentPose.NearZ) > tolerance || std::abs(previousPose.FarZ - currentPose.FarZ) > tolerance;
	const bool bOrthographicHeightChanged = std::abs(previousPose.OrthographicHeightMeters - currentPose.OrthographicHeightMeters) > tolerance;
	const bool bFrustumChanged = bClipPlanesChanged || bOrthographicHeightChanged;
	return bLensChanged || bFrustumChanged;
}

bool RenderViewState::IsLikelyCameraCut(const CameraPose& previousPose, const CameraPose& currentPose) noexcept
{
	const DirectX::XMVECTOR currentPosition = DirectX::XMLoadFloat3(&currentPose.Position);
	const DirectX::XMVECTOR previousPosition = DirectX::XMLoadFloat3(&previousPose.Position);
	const DirectX::XMVECTOR eyeDelta = DirectX::XMVectorSubtract(currentPosition, previousPosition);
	const float positionDeltaMeters = DirectX::XMVectorGetX(DirectX::XMVector3Length(eyeDelta));
	if (positionDeltaMeters > RenderViewStatePolicy::CutPositionDeltaMeters)
	{
		return true;
	}

	const DirectX::XMVECTOR previousDirection = DirectX::XMLoadFloat3(&previousPose.Direction);
	const DirectX::XMVECTOR currentDirection = DirectX::XMLoadFloat3(&currentPose.Direction);
	const float directionDot = DirectX::XMVectorGetX(DirectX::XMVector3Dot(previousDirection, currentDirection));
	if (directionDot < RenderViewStatePolicy::CutViewDirectionDotThreshold)
	{
		return true;
	}

	return std::abs(previousPose.FovYDegrees - currentPose.FovYDegrees) > RenderViewStatePolicy::CutFovDeltaDegrees;
}

void RenderViewState::UpdateTemporal(RenderView& view, const RenderViewBuildRequest& request) noexcept
{
	const RenderViewStateIdentity identity{.ViewportId = view.viewportId, .Selection = view.selection.Value, .Kind = view.kind, .Mode = view.viewMode};
	const CameraPose pose = CapturePose(view);
	const bool bCanReuseHistory = !m_bResetHistory && identity == m_identity;
	const bool bProjectionContinuous = bCanReuseHistory && !HasProjectionChange(m_previousPose, pose);
	const bool bHistoryValid = bProjectionContinuous && !IsLikelyCameraCut(m_previousPose, pose);

	ViewTemporalUniformData temporal{};
	// Jitter needs a temporal resolve to integrate it; without one it only shakes the image.
	if (request.bTemporalJitter)
	{
		temporal.CurrentJitterNdc = GenerateHaltonJitterNdc(request.RenderExtent, request.OutputExtent, request.FrameId);
	}
	temporal.PreviousJitterNdc = m_previousJitterNdc;
	if (bHistoryValid)
	{
		temporal.PreviousWorldToViewMatrix = m_previousPose.WorldToViewMatrix;
		temporal.PreviousViewToClipMatrix = m_previousPose.ViewToClipMatrix;
		temporal.PreviousWorldToClipMatrix = m_previousPose.WorldToClipMatrix;
		temporal.HistoryValid = 1u;
	}

	view.temporalUniform = temporal;
	m_identity = identity;
	m_previousPose = pose;
	m_previousJitterNdc = temporal.CurrentJitterNdc;
	m_bResetHistory = false;
}
