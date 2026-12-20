#pragma once

#include "Animation/AnimationClipResource.h"

#include <limits>
#include <span>
#include <vector>
#include <memory>
#include <DirectXMath.h>
#include <ozz/animation/runtime/sampling_job.h>
#include <ozz/base/maths/soa_transform.h>
#include <ozz/base/maths/simd_math.h>

struct LevelResources;
struct RenderSceneDynamicData;
struct SkeletonResource;
struct WorldMeshReadData;

namespace ECS
{
	struct MeshInstance;

	class AnimationEvaluationStorage final
	{
	public:
		void Prepare(std::span<const WorldMeshReadData> meshes, std::span<const MeshInstance> bindings, std::vector<AnimationClipResource> clips, const LevelResources& resources);

		bool Evaluate(std::uint32_t begin, std::uint32_t end, float deltaSeconds);

		std::uint32_t GetPoseCount() const noexcept { return static_cast<std::uint32_t>(m_poseWork.size()); }

		void BuildSkinningSubmission(std::uint32_t sceneIdentity, RenderSceneDynamicData& dynamic) const;

	private:
		static constexpr auto InvalidJointOffset = (std::numeric_limits<std::uint32_t>::max)();

		struct PoseWorkSlot final
		{
			AnimationClipResource Clip;
			const SkeletonResource* Skeleton = nullptr;
			float TimeSeconds = 0.0f;
			std::unique_ptr<ozz::animation::SamplingJob::Context> Context;
			std::vector<ozz::math::SoaTransform> LocalTransforms;
			std::vector<ozz::math::Float4x4> ModelSpaceTransforms;
			std::uint32_t JointMatrixOffset = InvalidJointOffset;
		};

		struct SkinningBinding final
		{
			std::uint32_t MeshIndex;
			std::size_t PoseIndex;
		};

		void BindPoseOutput(PoseWorkSlot& pose);
		bool EvaluatePose(PoseWorkSlot& pose);
		void BindClips(std::vector<AnimationClipResource> clips, const LevelResources& resources);
		void BindSkinningOutputs(std::span<const WorldMeshReadData> meshes, std::span<const MeshInstance> bindings);

		std::vector<PoseWorkSlot> m_poseWork;
		std::vector<SkinningBinding> m_skinningBindings;
		std::vector<DirectX::XMFLOAT4X4> m_jointMatrices;
	};
}
