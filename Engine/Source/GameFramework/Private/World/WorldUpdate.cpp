// Advances the world state by one frame: the active camera and the animations.

#include "World/GameWorldState.h"

#include <algorithm>
#include <atomic>
#include <cmath>

bool GameWorldState::Update(enki::TaskScheduler* frameLane, const CameraInputIntent& intent, const CameraNavigationSettings& navigation, float deltaSeconds)
{
	UpdateCamera(intent, navigation, deltaSeconds);
	const bool bUpdate = EvaluateAnimation(frameLane, deltaSeconds);
	return bUpdate;
}

void GameWorldState::UpdateCamera(const CameraInputIntent& intent, const CameraNavigationSettings& navigation, float deltaSeconds)
{
	const EntityId::Slot index = m_scene->ActiveCamera;
	const CameraDesc& description = m_scene->Cameras.GetComponents()[index].Description;
	CameraNavigationState pose{description.Position, description.YawRadians, description.PitchRadians};
	const bool bApply = CameraNavigation::Apply(intent, navigation, deltaSeconds, pose);
	if (bApply)
	{
		WorldCameraReadData& camera = EditScene().Cameras.EditAt(index);
		camera.Description.Position = pose.Position;
		camera.Description.YawRadians = std::remainder(pose.YawRadians, DirectX::XM_2PI);
		camera.Description.PitchRadians = pose.PitchRadians;
		camera.RollRadians = 0.0f;
	}
}

bool GameWorldState::EvaluateAnimation(enki::TaskScheduler* frameLane, float deltaSeconds)
{
	const std::uint32_t poseCount = m_animation.GetPoseCount();
	const bool bSkipEvaluation = !frameLane || poseCount == 0;
	if (bSkipEvaluation)
	{
		const bool bAnimation = m_animation.Evaluate(0, poseCount, deltaSeconds);
		return bAnimation;
	}

	std::atomic<bool> bSucceeded{true};
	enki::TaskSet animation(
		poseCount,
		[this, deltaSeconds, &bSucceeded](enki::TaskSetPartition range, std::uint32_t) noexcept
		{
			const bool bEvaluationFailed = !m_animation.Evaluate(range.start, range.end, deltaSeconds);
			if (bEvaluationFailed)
			{
				bSucceeded.store(false, std::memory_order_relaxed);
			}
		});

	// Up to four poses run as one range; more split into at most sixteen ranges of at least two poses.
	animation.m_MinRange = poseCount <= 4 ? poseCount : (std::max) (2u, 1u + poseCount / 16);
	frameLane->AddTaskSetToPipe(&animation);
	frameLane->WaitforTask(&animation);

	const bool bAnimation = bSucceeded.load(std::memory_order_relaxed);
	return bAnimation;
}
