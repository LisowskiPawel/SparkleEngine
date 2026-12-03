#pragma once

#include "GameFramework/Public/World/EntityId.h"
#include "World/ECS/Components/AnimationComponents.h"
#include "World/Resources/AnimationClipResourceStore.h"

#include <cstdint>
#include <span>
#include <vector>
#include <memory>
#include <DirectXMath.h>
#include <ozz/animation/runtime/sampling_job.h>
#include <ozz/base/maths/soa_transform.h>
#include <ozz/base/maths/simd_math.h>

class SkeletonResourceStore;
struct SkeletonResource;

namespace ECS
{
	class EntityRegistry;

	class AnimationEvaluationStorage final
	{
	public:
		struct PoseWorkSlot final
		{
			EntityId Entity;
			AnimationResourceHandle Clip;
			const SkeletonResource* Skeleton = nullptr;
			std::uint64_t SourceInstanceId = 0;
			std::unique_ptr<ozz::animation::SamplingJob::Context> Context;
			std::vector<ozz::math::SoaTransform> LocalTransforms;
			std::vector<ozz::math::Float4x4> ModelSpaceTransforms;
			std::vector<DirectX::XMFLOAT4X4> JointMatrices;
		};

		void Prepare(EntityRegistry& registry, const AnimationClipResourceStore& clips, const SkeletonResourceStore& skeletons);

		std::span<PoseWorkSlot> GetPoseWork() noexcept { return m_poseWork; }

		std::span<const PoseWorkSlot> GetPoseWork() const noexcept { return m_poseWork; }

	private:
		void BuildPoseWork(const EntityRegistry& registry, const AnimationClipResourceStore& clips);
		void AppendPoseWork(EntityId entity, AnimationResourceHandle clipHandle, const BoundAnimationClip& clip);
		void BindSkinningOutputs(EntityRegistry& registry, const SkeletonResourceStore& skeletons);

		std::vector<PoseWorkSlot> m_poseWork;
	};
}
