#include "PCH.h"

#include "View/RenderViewState.h"
#include "View/RenderView.h"
#include "View/RenderViewBuilder.h"

#include "Core/Public/Math/WorldCoordinateSystem.h"
#include "Temporal/TemporalJitterPatterns.h"

#include <cmath>

static DirectX::XMFLOAT3 NormalizeViewDirection(const DirectX::XMFLOAT3& value)
{
	const float lengthSquared = value.x * value.x + value.y * value.y + value.z * value.z;
	if (lengthSquared < 1e-8f)
	{
		return {WorldCoordinates::kForwardX, WorldCoordinates::kForwardY, WorldCoordinates::kForwardZ};
	}

	const float inverseLength = 1.0f / std::sqrt(lengthSquared);
	return {value.x * inverseLength, value.y * inverseLength, value.z * inverseLength};
}

class RenderViewStatePolicy final
{
public:
	static constexpr std::uint32_t MaximumCachedJitteredFrames = 16u;

	static constexpr float CutPositionDeltaMeters = 5.0f;
	static constexpr float CutViewDirectionDotThreshold = 0.8660254f;
	static constexpr float CutFovDeltaDegrees = 6.0f;
};

RenderViewInvalidationReason RenderViewState::CombineInvalidationReasons(RenderViewInvalidationReason left, RenderViewInvalidationReason right) noexcept
{
	return static_cast<RenderViewInvalidationReason>(static_cast<std::uint32_t>(left) | static_cast<std::uint32_t>(right));
}

void RenderViewState::Invalidate(RenderViewInvalidationReason reason) noexcept
{
	m_pendingInvalidationReasons = CombineInvalidationReasons(m_pendingInvalidationReasons, reason);
}

void RenderViewState::ObserveIdentityAndGenerations(const RenderViewStateBuildInput& input) noexcept
{
	if (!m_bHasIdentity || !(m_identity == input.Identity))
	{
		Invalidate(RenderViewInvalidationReason::ViewIdentity);
	}
	if (m_bHasIdentity && m_sceneGeneration != input.SceneGeneration)
	{
		Invalidate(RenderViewInvalidationReason::SceneGeneration);
	}
	if (m_bHasIdentity && m_shaderGeneration != input.ShaderGeneration)
	{
		Invalidate(RenderViewInvalidationReason::ShaderGeneration);
	}
	if (m_bHasIdentity && m_imageProviderGeneration != input.ImageProviderGeneration)
	{
		Invalidate(RenderViewInvalidationReason::ImageProviderGeneration);
	}
	if (m_bHasIdentity && m_graphTopologyGeneration != input.GraphTopologyGeneration)
	{
		Invalidate(RenderViewInvalidationReason::GraphTopology);
	}

	m_identity = input.Identity;
	m_sceneGeneration = input.SceneGeneration;
	m_shaderGeneration = input.ShaderGeneration;
	m_imageProviderGeneration = input.ImageProviderGeneration;
	m_graphTopologyGeneration = input.GraphTopologyGeneration;
	m_bHasIdentity = true;
}

RenderViewState::CameraPose RenderViewState::CapturePose(const RenderViewStateBuildInput& input) noexcept
{
	return CameraPose{
	    .WorldToViewMatrix = input.CameraUniform.ViewMTX,
	    .ViewToClipMatrix = input.CameraUniform.ProjectionMTX,
	    .WorldToClipMatrix = input.CameraUniform.ViewProjMTX,
	    .Position = input.Camera.Position,
	    .Direction = NormalizeViewDirection(input.Camera.Direction),
	    .ProjectionKind = input.Camera.ProjectionKind,
	    .FovYDegrees = input.Camera.FovYDegrees,
	    .NearZ = input.Camera.NearZ,
	    .FarZ = input.Camera.FarZ,
	    .OrthographicHeightMeters = input.Camera.OrthographicHeightMeters};
}

bool RenderViewState::HasProjectionChange(const CameraPose& previousPose, const CameraPose& currentPose) noexcept
{
	constexpr float tolerance = 1.0e-6f;

	return previousPose.ProjectionKind != currentPose.ProjectionKind || std::abs(previousPose.FovYDegrees - currentPose.FovYDegrees) > tolerance
	    || std::abs(previousPose.NearZ - currentPose.NearZ) > tolerance || std::abs(previousPose.FarZ - currentPose.FarZ) > tolerance
	    || std::abs(previousPose.OrthographicHeightMeters - currentPose.OrthographicHeightMeters) > tolerance;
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

ViewTemporalUniformData RenderViewState::BuildTemporal(const RenderViewStateBuildInput& input) noexcept
{
	ObserveIdentityAndGenerations(input);
	const CameraPose currentPose = CapturePose(input);
	if (m_bHasPreviousPose && HasProjectionChange(m_previousPose, currentPose))
	{
		Invalidate(RenderViewInvalidationReason::ProjectionChange);
	}
	if (m_bHasPreviousPose && IsLikelyCameraCut(m_previousPose, currentPose))
	{
		Invalidate(RenderViewInvalidationReason::CameraDiscontinuity);
	}

	m_temporalSampleIndex = static_cast<std::uint32_t>(input.FrameId % RenderViewStatePolicy::MaximumCachedJitteredFrames);
	ViewTemporalUniformData temporal = {};

	temporal.CurrentJitterNdc = TemporalJitterPatterns::GenerateJitterOffset(
	    static_cast<float>(input.RenderExtent.Width),
	    static_cast<float>(input.RenderExtent.Height),
	    m_temporalSampleIndex,
	    TemporalJitterPatterns::Pattern::Halton);

	temporal.PreviousJitterNdc = m_previousJitterNdc;

	const bool bHistoryValid = m_bHasPreviousPose && m_pendingInvalidationReasons == RenderViewInvalidationReason::None;
	if (bHistoryValid)
	{
		temporal.PreviousWorldToViewMatrix = m_previousPose.WorldToViewMatrix;
		temporal.PreviousViewToClipMatrix = m_previousPose.ViewToClipMatrix;
		temporal.PreviousWorldToClipMatrix = m_previousPose.WorldToClipMatrix;
		temporal.HistoryValid = 1u;
	}

	m_previousPose = currentPose;
	m_previousJitterNdc = temporal.CurrentJitterNdc;
	m_bHasPreviousPose = true;
	m_lastInvalidationReasons = m_pendingInvalidationReasons;
	m_pendingInvalidationReasons = RenderViewInvalidationReason::None;
	return temporal;
}

void RenderViewState::UpdateTemporal(RenderView& view, const RenderViewBuildRequest& request) noexcept
{
	view.temporalUniform = BuildTemporal(
	    RenderViewStateBuildInput{
	        .Camera = view.camera,
	        .CameraUniform = view.cameraUniform,
	        .Identity =
	            {
	                .ViewportId = view.viewportId,
	                .Selection = view.selection.Value,
	                .Kind = view.kind,
	                .Mode = view.viewMode,
	            },
	        .RenderExtent = request.RenderExtent,
	        .FrameId = request.FrameId,
	        .SceneGeneration = request.SceneGeneration,
	        .ShaderGeneration = request.ShaderGeneration,
	        .ImageProviderGeneration = request.ImageProviderGeneration,
	        .GraphTopologyGeneration = request.GraphTopologyGeneration});
}
