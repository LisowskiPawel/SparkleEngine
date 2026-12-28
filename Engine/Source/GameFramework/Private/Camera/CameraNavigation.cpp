// Flies a free camera from one frame of input intent.

#include "GameFramework/Public/Camera/CameraNavigation.h"

#include "Core/Public/Math/WorldCoordinateSystem.h"

#include <cmath>

static DirectX::XMVECTOR ForwardDirection(const CameraNavigationState& state) noexcept
{
	const DirectX::XMVECTOR orientation = DirectX::XMQuaternionRotationRollPitchYaw(state.PitchRadians, state.YawRadians, 0.0f);
	const DirectX::XMVECTOR forward = DirectX::XMLoadFloat3(&WorldCoordinates::kForward);
	auto forwardDirection = DirectX::XMVector3Rotate(forward, orientation);
	return forwardDirection;
}

bool CameraNavigation::Apply(const CameraInputIntent& intent, const CameraNavigationSettings& settings, float deltaSeconds, CameraNavigationState& state) noexcept
{
	bool bChanged = false;
	const bool bHasLookDelta = intent.LookDeltaX != 0.0f || intent.LookDeltaY != 0.0f;
	if (bHasLookDelta)
	{
		const float rotationSpeedRadiansPerPixel = DirectX::XMConvertToRadians(settings.RotationSpeedDegreesPerPixel);
		const float ySign = settings.bInvertY ? -1.0f : 1.0f;
		state.PitchRadians += ySign * intent.LookDeltaY * rotationSpeedRadiansPerPixel;
		state.YawRadians += intent.LookDeltaX * rotationSpeedRadiansPerPixel;
		bChanged = true;
	}

	const bool bHorizontalMovement = intent.ForwardAxis != 0.0f || intent.RightAxis != 0.0f;
	const bool bMovementRequested = bHorizontalMovement || intent.UpAxis != 0.0f;
	if (!bMovementRequested)
	{
		return bChanged;
	}

	const float speed = settings.MoveSpeedMetersPerSecond * (intent.bSprint ? settings.SprintMultiplier : 1.0f);
	const float distance = speed * deltaSeconds;

	const DirectX::XMVECTOR forward = ForwardDirection(state);
	const auto yawCosine = std::cos(state.YawRadians);
	const DirectX::XMVECTOR right = DirectX::XMVectorSet(yawCosine, 0.0f, -std::sin(state.YawRadians), 0.0f);

	DirectX::XMVECTOR translation = DirectX::XMLoadFloat3(&state.Position);
	const auto replicatedValue = DirectX::XMVectorReplicate(distance * intent.ForwardAxis);
	translation = DirectX::XMVectorMultiplyAdd(forward, replicatedValue, translation);

	const auto rightStep = DirectX::XMVectorReplicate(distance * intent.RightAxis);
	translation = DirectX::XMVectorMultiplyAdd(right, rightStep, translation);

	const DirectX::XMVECTOR up = DirectX::XMLoadFloat3(&WorldCoordinates::kUp);
	const auto verticalStep = DirectX::XMVectorReplicate(distance * intent.UpAxis);
	translation = DirectX::XMVectorMultiplyAdd(up, verticalStep, translation);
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
	const bool bHasStepCount = stepCount != 0.0f;
	if (bHasStepCount)
	{
		settings.MoveSpeedMetersPerSecond *= std::pow(1.25f, stepCount);
	}
}
