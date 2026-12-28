// Plays the animation clips of one level and produces the joint matrices its skinned meshes are drawn with.

#include "Animation/AnimationPlayback.h"

#include "Core/Public/Diagnostics/Error.h"
#include "World/GameWorldState.h"

#include <ozz/animation/runtime/local_to_model_job.h>

#include <algorithm>
#include <cmath>

void AnimationPlayback::Prepare(
	std::span<const WorldMeshReadData> meshes,
	std::span<const MeshInstance> bindings,
	std::vector<AnimationClipResource> clips,
	std::vector<SkeletonResource> skeletons,
	std::uint32_t sceneIdentity)
{
	// Each clip's skeleton index refers to this skeleton order.
	m_skeletons = std::move(skeletons);
	const auto clipCount = clips.size();
	m_poses.reserve(clipCount);
	for (AnimationClipResource& clip : clips)
	{
		m_poses.push_back({.Clip = std::move(clip)});
	}

	for (std::uint32_t meshIndex = 0; meshIndex < meshes.size(); ++meshIndex)
	{
		const bool bNotSkeletal = meshes[meshIndex].Kind != SceneMeshKind::Skeletal;
		if (bNotSkeletal)
		{
			continue;
		}

		const MeshInstance& mesh = bindings[meshIndex];
		const auto pose = std::ranges::find_if(
			m_poses,
			[&](const Pose& candidate)
			{
				const bool bMatchesSkeleton = m_skeletons[candidate.Clip.SkeletonIndex].AssetId == mesh.SkeletonAssetId;
				const bool bMatches = bMatchesSkeleton && candidate.Clip.SourceInstanceId == mesh.SourceInstanceId;
				return bMatches;
			});
		const bool bMissingPose = pose == m_poses.end();
		if (bMissingPose)
		{
			continue;
		}

		const bool bJointMatrixOffsetMatches = pose->JointMatrixOffset == kUnboundJointOffset;
		if (bJointMatrixOffsetMatches)
		{
			BindPoseOutput(*pose);
		}

		m_jointMatrixRanges.push_back(
			{.Object = RenderObjectId::FromParts(meshIndex, sceneIdentity),
				.JointMatrixOffset = pose->JointMatrixOffset,
				.JointMatrixCount = static_cast<std::uint32_t>(m_skeletons[pose->Clip.SkeletonIndex].Joints.size())});
	}

	std::erase_if(
		m_poses,
		[](const Pose& pose)
		{
			const bool bMatches = pose.JointMatrixOffset == kUnboundJointOffset;
			return bMatches;
		});
}

void AnimationPlayback::BindPoseOutput(Pose& pose)
{
	const SkeletonResource& skeleton = m_skeletons[pose.Clip.SkeletonIndex];
	const std::size_t jointCount = skeleton.Joints.size();
	const std::size_t offset = m_jointMatrices.size();
	const bool bJointCountAboveLimit = jointCount > kUnboundJointOffset - offset;
	if (bJointCountAboveLimit)
	{
		throw Diagnostics::Error("Scene joint matrices exceed the render submission range.");
	}

	const auto evaluationJointCount = skeleton.Evaluation.num_joints();
	pose.Context = std::make_unique<ozz::animation::SamplingJob::Context>(evaluationJointCount);

	const auto soaJointCount = skeleton.Evaluation.num_soa_joints();
	pose.LocalTransforms.resize(soaJointCount);
	pose.ModelSpaceTransforms.resize(evaluationJointCount);
	m_jointMatrices.resize(offset + jointCount);
	pose.JointMatrixOffset = static_cast<std::uint32_t>(offset);
}

bool AnimationPlayback::EvaluatePose(Pose& pose) noexcept
{
	const AnimationClipResource& clip = pose.Clip;
	const SkeletonResource& skeleton = m_skeletons[clip.SkeletonIndex];
	ozz::animation::SamplingJob sampling;
	sampling.animation = &clip.Animation;
	sampling.context = pose.Context.get();
	sampling.ratio = clip.DurationSeconds > 0.0f ? pose.TimeSeconds / clip.DurationSeconds : 0.0f;
	sampling.output = ozz::make_span(pose.LocalTransforms);
	ozz::animation::LocalToModelJob hierarchy;
	hierarchy.skeleton = &skeleton.Evaluation;
	hierarchy.input = ozz::make_span(pose.LocalTransforms);
	hierarchy.output = ozz::make_span(pose.ModelSpaceTransforms);
	const bool bBuildFailed = !sampling.Run() || !hierarchy.Run();
	if (bBuildFailed)
	{
		return false;
	}

	// Each pose owns its own range of the matrix buffer, so workers never write the same element.
	const std::span<DirectX::XMFLOAT4X4> matrices = std::span(m_jointMatrices).subspan(pose.JointMatrixOffset, skeleton.Joints.size());
	for (std::size_t index = 0; index < matrices.size(); ++index)
	{
		const Assets::SkeletonJoint& joint = skeleton.Joints[index];
		const ozz::math::Float4x4& model = pose.ModelSpaceTransforms[joint.EvaluationJointIndex];
		DirectX::XMFLOAT4X4 rowModel;
		for (int row = 0; row < 4; ++row)
		{
			ozz::math::StorePtrU(model.cols[row], rowModel.m[row]);
		}

		const DirectX::XMMATRIX inverseBind = DirectX::XMLoadFloat4x4(&joint.InverseBindMatrix);
		const DirectX::XMMATRIX modelTransform = DirectX::XMLoadFloat4x4(&rowModel);
		const DirectX::XMMATRIX skinning = DirectX::XMMatrixMultiply(inverseBind, modelTransform);
		DirectX::XMStoreFloat4x4(&matrices[index], skinning);
	}

	return true;
}

bool AnimationPlayback::Evaluate(std::uint32_t begin, std::uint32_t end, float deltaSeconds) noexcept
{
	for (Pose& pose : std::span(m_poses).subspan(begin, end - begin))
	{
		const float duration = pose.Clip.DurationSeconds;
		const bool bHasDuration = duration > 0.0f;
		if (bHasDuration)
		{
			pose.TimeSeconds = std::fmod(pose.TimeSeconds + deltaSeconds, duration);
		}

		const bool bPoseFailed = !std::isfinite(pose.TimeSeconds) || !EvaluatePose(pose);
		if (bPoseFailed)
		{
			return false;
		}
	}

	return true;
}
