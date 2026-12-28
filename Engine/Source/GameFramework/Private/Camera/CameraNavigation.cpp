// Flies a free camera from one frame of input intent.

#include "GameFramework/Public/Camera/CameraNavigation.h"

#include "Core/Public/Math/WorldCoordinateSystem.h"

#include <algorithm>
#include <cmath>

// A view straight up or down has no horizon to keep level.
static constexpr float MaximumPitchRadians = DirectX::XM_PIDIV2 - 0.01f;

static DirectX::XMVECTOR ForwardDirection(const CameraNavigationState& state) noexcept
{
	const float pitch = std::clamp(state.PitchRadians, -MaximumPitchRadians, MaximumPitchRadians);
	const DirectX::XMVECTOR orientation = DirectX::XMQuaternionRotationRollPitchYaw(pitch, state.YawRadians, 0.0f);
	const DirectX::XMVECTOR forward = DirectX::XMLoadFloat3(&WorldCoordinates::kForward);
	return DirectX::XMVector3Rotate(forward, orientation);
}

bool CameraNavigation::Apply(const CameraInputIntent& intent, const CameraNavigationSettings& settings, float deltaSeconds, CameraNavigationState& state) noexcept
{
	bool bChanged = false;
	if (intent.LookDeltaX != 0.0f || intent.LookDeltaY != 0.0f)
	{
		const float rotationSpeedRadiansPerPixel = DirectX::XMConvertToRadians(settings.RotationSpeedDegreesPerPixel);
		const float ySign = settings.bInvertY ? -1.0f : 1.0f;
		state.PitchRadians = std::clamp(state.PitchRadians + ySign * intent.LookDeltaY * rotationSpeedRadiansPerPixel, -MaximumPitchRadians, MaximumPitchRadians);
		state.YawRadians += intent.LookDeltaX * rotationSpeedRadiansPerPixel;
		bChanged = true;
	}

	const bool bHorizontalMovement = intent.ForwardAxis != 0.0f || intent.RightAxis != 0.0f;
	const bool bMovementRequested = bHorizontalMovement || intent.UpAxis != 0.0f;
	if (deltaSeconds <= 0.0f || !bMovementRequested)
	{
		return bChanged;
	}

	const float speed = settings.MoveSpeedMetersPerSecond * (intent.bSprint ? settings.SprintMultiplier : 1.0f);
	const float distance = speed * deltaSeconds;
	const DirectX::XMVECTOR forward = ForwardDirection(state);
	const DirectX::XMVECTOR right = DirectX::XMVectorSet(std::cos(state.YawRadians), 0.0f, -std::sin(state.YawRadians), 0.0f);
	DirectX::XMVECTOR translation = DirectX::XMLoadFloat3(&state.Position);
	translation = DirectX::XMVectorMultiplyAdd(forward, DirectX::XMVectorReplicate(distance * intent.ForwardAxis), translation);
	translation = DirectX::XMVectorMultiplyAdd(right, DirectX::XMVectorReplicate(distance * intent.RightAxis), translation);
	const DirectX::XMVECTOR up = DirectX::XMLoadFloat3(&WorldCoordinates::kUp);
	translation = DirectX::XMVectorMultiplyAdd(up, DirectX::XMVectorReplicate(distance * intent.UpAxis), translation);
	DirectX::XMStoreFloat3(&state.Position, translation);
	return true;
}

DirectX::XMFLOAT3 CameraNavigation::BuildDirection(const CameraNavigationState& state) noexcept
{
	DirectX::XMFLOAT3 result;
	const DirectX::XMVECTOR forward = ForwardDirection(state);
	DirectX::XMStoreFloat3(&result, forward);
	return result;
}

void CameraNavigation::ApplySpeedSteps(CameraNavigationSettings& settings, float stepCount) noexcept
{
	if (stepCount != 0.0f)
	{
		const float speed = settings.MoveSpeedMetersPerSecond * std::pow(1.25f, stepCount);
		settings.MoveSpeedMetersPerSecond = std::clamp(speed, settings.MinimumMoveSpeedMetersPerSecond, settings.MaximumMoveSpeedMetersPerSecond);
	}
}
