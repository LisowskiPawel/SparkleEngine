// Advances the world state by one frame: the active camera and the animations.

#include "World/GameWorldState.h"

#include <algorithm>
#include <atomic>
#include <cmath>

bool GameWorldState::Update(enki::TaskScheduler* frameLane, const CameraInputIntent& intent, const CameraNavigationSettings& navigation, float deltaSeconds)
{
	const float elapsedSeconds = (std::max) (0.0f, deltaSeconds);
	UpdateCamera(intent, navigation, elapsedSeconds);
	return EvaluateAnimation(frameLane, elapsedSeconds);
}

void GameWorldState::UpdateCamera(const CameraInputIntent& intent, const CameraNavigationSettings& navigation, float deltaSeconds)
{
	const EntityId::Slot index = m_scene->ActiveCamera;
	const CameraDesc& description = m_scene->Cameras.GetComponents()[index].Description;
	CameraNavigationState pose{description.position, description.yawRadians, description.pitchRadians};
	if (CameraNavigation::Apply(intent, navigation, deltaSeconds, pose))
	{
		WorldCameraReadData& camera = EditScene().Cameras.EditAt(index);
		camera.Description.position = pose.Position;
		camera.Description.yawRadians = std::remainder(pose.YawRadians, DirectX::XM_2PI);
		camera.Description.pitchRadians = pose.PitchRadians;
		camera.RollRadians = 0.0f;
	}
}

bool GameWorldState::EvaluateAnimation(enki::TaskScheduler* frameLane, float deltaSeconds)
{
	const std::uint32_t poseCount = m_animation.GetPoseCount();
	if (!frameLane || poseCount == 0)
	{
		return m_animation.Evaluate(0, poseCount, deltaSeconds);
	}

	std::atomic<bool> bSucceeded{true};
	enki::TaskSet animation(
		poseCount,
		[this, deltaSeconds, &bSucceeded](enki::TaskSetPartition range, std::uint32_t) noexcept
		{
			if (!m_animation.Evaluate(range.start, range.end, deltaSeconds))
			{
				bSucceeded.store(false, std::memory_order_relaxed);
			}
		});
	// Up to four poses run as one range; more split into at most sixteen ranges of at least two poses.
	animation.m_MinRange = poseCount <= 4 ? poseCount : (std::max) (2u, 1u + poseCount / 16);
	frameLane->AddTaskSetToPipe(&animation);
	frameLane->WaitforTask(&animation);
	return bSucceeded.load(std::memory_order_relaxed);
}
