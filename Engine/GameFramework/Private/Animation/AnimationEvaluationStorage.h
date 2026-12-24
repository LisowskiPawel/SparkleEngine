#pragma once

#include "Animation/AnimationClipResource.h"
#include "Animation/SkeletonResource.h"
#include "GameFramework/Public/Rendering/RenderSceneDelta.h"

#include <limits>
#include <span>
#include <utility>
#include <vector>
#include <memory>
#include <DirectXMath.h>
#include <ozz/animation/runtime/sampling_job.h>
#include <ozz/base/maths/soa_transform.h>
#include <ozz/base/maths/simd_math.h>

struct WorldMeshReadData;

namespace ECS
{
	struct MeshInstance;

	class AnimationEvaluationStorage final
	{
	public:
		void Prepare(
		    std::span<const WorldMeshReadData> meshes,
		    std::span<const MeshInstance> bindings,
		    std::vector<AnimationClipResource> clips,
		    std::vector<SkeletonResource> skeletons,
		    std::uint32_t sceneIdentity);

		bool Evaluate(std::uint32_t begin, std::uint32_t end, float deltaSeconds) noexcept;

		std::uint32_t GetPoseCount() const noexcept { return static_cast<std::uint32_t>(m_poseWork.size()); }

		const std::vector<DirectX::XMFLOAT4X4>& GetJointMatrices() const noexcept { return m_jointMatrices; }

		std::vector<RenderJointMatrixRange> TakeJointMatrixRanges() noexcept { return std::move(m_jointMatrixRanges); }

	private:
		static constexpr auto InvalidJointOffset = (std::numeric_limits<std::uint32_t>::max)();

		struct PoseWorkSlot final
		{
			AnimationClipResource Clip;
			float TimeSeconds = 0.0f;
			std::unique_ptr<ozz::animation::SamplingJob::Context> Context;
			std::vector<ozz::math::SoaTransform> LocalTransforms;
			std::vector<ozz::math::Float4x4> ModelSpaceTransforms;
			std::uint32_t JointMatrixOffset = InvalidJointOffset;
		};

		void BindPoseOutput(PoseWorkSlot& pose);
		bool EvaluatePose(PoseWorkSlot& pose) noexcept;
		void BindSkinningOutputs(std::span<const WorldMeshReadData> meshes, std::span<const MeshInstance> bindings, std::uint32_t sceneIdentity);

		std::vector<SkeletonResource> m_skeletons;
		std::vector<PoseWorkSlot> m_poseWork;
		std::vector<RenderJointMatrixRange> m_jointMatrixRanges;
		std::vector<DirectX::XMFLOAT4X4> m_jointMatrices;
	};
}
