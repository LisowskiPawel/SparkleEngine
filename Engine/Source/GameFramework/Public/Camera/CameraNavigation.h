// Flies a free camera from one frame of input intent.

#pragma once

#include "GameFramework/Public/GameFrameworkAPI.h"

#include <DirectXMath.h>

struct CameraInputIntent final
{
	float ForwardAxis = 0.0f;
	float RightAxis = 0.0f;
	float UpAxis = 0.0f;
	float LookDeltaX = 0.0f;
	float LookDeltaY = 0.0f;
	float SpeedStepCount = 0.0f;
	bool bSprint = false;
};

struct CameraNavigationSettings final
{
	float MoveSpeedMetersPerSecond = 0.15f;
	float MinimumMoveSpeedMetersPerSecond = 0.0001f;
	float MaximumMoveSpeedMetersPerSecond = 1000.0f;
	float RotationSpeedDegreesPerPixel = 0.0716197f;
	float SprintMultiplier = 2.0f;
	bool bInvertY = false;

	bool operator==(const CameraNavigationSettings&) const noexcept = default;
};

struct CameraNavigationState final
{
	DirectX::XMFLOAT3 Position{0.0f, 0.0f, 0.0f};
	float YawRadians = 0.0f;
	float PitchRadians = 0.0f;
};

namespace CameraNavigation
{
	// Returns whether the intent moved or turned the camera.
	SPARKLE_GAMEFRAMEWORK_API bool Apply(const CameraInputIntent& intent, const CameraNavigationSettings& settings, float deltaSeconds, CameraNavigationState& state) noexcept;
	SPARKLE_GAMEFRAMEWORK_API DirectX::XMFLOAT3 BuildDirection(const CameraNavigationState& state) noexcept;
	SPARKLE_GAMEFRAMEWORK_API void ApplySpeedSteps(CameraNavigationSettings& settings, float stepCount) noexcept;
}
