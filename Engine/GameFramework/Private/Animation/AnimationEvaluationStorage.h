#pragma once

#include "World/ECS/Components/AnimationComponents.h"

#include <cstdint>
#include <span>
#include <vector>
#include <memory>
#include <DirectXMath.h>
#include <ozz/animation/runtime/sampling_job.h>
#include <ozz/base/maths/soa_transform.h>
#include <ozz/base/maths/simd_math.h>

namespace ECS
{
	class AnimationClipResourceStore;
	class EntityRegistry;
	struct BoundAnimationClip;

	class AnimationEvaluationStorage final
	{
	public:
		struct PoseWorkSlot final
		{
			AnimationState& Playback;
			const BoundAnimationClip& Clip;
			std::unique_ptr<ozz::animation::SamplingJob::Context> Context;
			std::vector<ozz::math::SoaTransform> LocalTransforms;
			std::vector<ozz::math::Float4x4> ModelSpaceTransforms;
			std::vector<DirectX::XMFLOAT4X4> JointMatrices;
		};

		void Prepare(EntityRegistry& registry, const AnimationClipResourceStore& clips);

		std::span<PoseWorkSlot> GetPoseWork() noexcept { return m_poseWork; }

		std::span<const PoseWorkSlot> GetPoseWork() const noexcept { return m_poseWork; }

	private:
		void BuildPoseWork(std::span<AnimationState> playbacks, const AnimationClipResourceStore& clips);
		void BindSkinningOutputs(EntityRegistry& registry);

		std::vector<PoseWorkSlot> m_poseWork;
	};
}
