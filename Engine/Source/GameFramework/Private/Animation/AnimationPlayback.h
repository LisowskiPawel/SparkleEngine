// Plays the animation clips of one level and produces the joint matrices its skinned meshes are drawn with.

#pragma once

#include "Animation/AnimationClipResource.h"
#include "Animation/SkeletonResource.h"
#include "GameFramework/Public/Rendering/RenderSceneUpdate.h"

#include <ozz/animation/runtime/sampling_job.h>
#include <ozz/base/maths/simd_math.h>
#include <ozz/base/maths/soa_transform.h>

#include <DirectXMath.h>

#include <limits>
#include <memory>
#include <span>
#include <utility>
#include <vector>

struct MeshInstance;
struct WorldMeshReadData;

class AnimationPlayback final
{
public:
	// Binds each skeletal mesh to the clip that animates its skeleton and source instance. Clips no mesh uses are dropped.
	void Prepare(
		std::span<const WorldMeshReadData> meshes,
		std::span<const MeshInstance> bindings,
		std::vector<AnimationClipResource> clips,
		std::vector<SkeletonResource> skeletons,
		std::uint32_t sceneIdentity);

	// Advances and evaluates a range of poses. Separate ranges may run on separate workers.
	bool Evaluate(std::uint32_t begin, std::uint32_t end, float deltaSeconds) noexcept;

	std::uint32_t GetPoseCount() const noexcept
	{
		const std::uint32_t poseCount = static_cast<std::uint32_t>(m_poses.size());
		return poseCount;
	}

	const std::vector<DirectX::XMFLOAT4X4>& GetJointMatrices() const noexcept { return m_jointMatrices; }

	std::vector<RenderJointMatrixRange> TakeJointMatrixRanges() noexcept { return std::move(m_jointMatrixRanges); }

private:
	static constexpr std::uint32_t kUnboundJointOffset = (std::numeric_limits<std::uint32_t>::max)();

	struct Pose final
	{
		AnimationClipResource Clip;
		float TimeSeconds = 0.0f;
		std::unique_ptr<ozz::animation::SamplingJob::Context> Context;
		std::vector<ozz::math::SoaTransform> LocalTransforms;
		std::vector<ozz::math::Float4x4> ModelSpaceTransforms;
		std::uint32_t JointMatrixOffset = kUnboundJointOffset;
	};

	void BindPoseOutput(Pose& pose);
	bool EvaluatePose(Pose& pose) noexcept;

	std::vector<SkeletonResource> m_skeletons;
	std::vector<Pose> m_poses;
	std::vector<RenderJointMatrixRange> m_jointMatrixRanges;
	std::vector<DirectX::XMFLOAT4X4> m_jointMatrices;
};
