#pragma once

#include "Animation/AnimationClipResource.h"

#include <span>
#include <vector>
#include <memory>
#include <DirectXMath.h>
#include <ozz/animation/runtime/sampling_job.h>
#include <ozz/base/maths/soa_transform.h>
#include <ozz/base/maths/simd_math.h>

struct LevelResources;
struct SkeletonResource;

namespace ECS
{
	class EntityRegistry;

	class AnimationEvaluationStorage final
	{
	public:
		struct PoseWorkSlot final
		{
			AnimationClipResource Clip;
			const SkeletonResource* Skeleton = nullptr;
			float TimeSeconds = 0.0f;
			std::unique_ptr<ozz::animation::SamplingJob::Context> Context;
			std::vector<ozz::math::SoaTransform> LocalTransforms;
			std::vector<ozz::math::Float4x4> ModelSpaceTransforms;
			std::vector<DirectX::XMFLOAT4X4> JointMatrices;
		};

		void Prepare(EntityRegistry& registry, std::vector<AnimationClipResource> clips, const LevelResources& resources);

		bool Evaluate(std::uint32_t begin, std::uint32_t end, float deltaSeconds);

		std::span<const PoseWorkSlot> GetPoseWork() const noexcept { return m_poseWork; }

	private:
		void BindClips(std::vector<AnimationClipResource> clips, const LevelResources& resources);
		void BindSkinningOutputs(EntityRegistry& registry);

		std::vector<PoseWorkSlot> m_poseWork;
	};
}
