#include "Animation/AnimationEvaluationStorage.h"

#include "Animation/SkeletonResource.h"
#include "Core/Public/Diagnostics/Error.h"
#include "GameFramework/Public/Rendering/RenderSceneDynamicData.h"
#include "World/ECS/Components/RenderingComponents.h"
#include "World/Resources/LevelResources.h"

#include <ozz/animation/runtime/local_to_model_job.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace ECS
{
	void AnimationEvaluationStorage::Prepare(
		std::span<const WorldMeshReadData> meshes,
		std::span<const MeshInstance> bindings,
		std::vector<AnimationClipResource> clips,
		const LevelResources& resources)
	{
		BindClips(std::move(clips), resources);
		BindSkinningOutputs(meshes, bindings);
	}

	void AnimationEvaluationStorage::BindClips(std::vector<AnimationClipResource> clips, const LevelResources& resources)
	{
		m_poseWork.reserve(clips.size());
		for (auto& clip : clips)
		{
			const auto* skeleton = resources.FindSkeleton(clip.targetSkeletonAssetId);
			if (!skeleton)
			{
				throw Diagnostics::Error("Animation playback requires its loaded skeleton.");
			}
			m_poseWork.push_back({.Clip = std::move(clip), .Skeleton = skeleton});
		}
	}

	void AnimationEvaluationStorage::BindPoseOutput(PoseWorkSlot& pose)
	{
		const auto& skeleton = *pose.Skeleton;
		const auto jointCount = skeleton.joints.size();
		const auto offset = m_jointMatrices.size();
		if (jointCount > InvalidJointOffset - offset)
		{
			throw Diagnostics::Error("Scene joint matrices exceed the render submission range.");
		}
		pose.Context = std::make_unique<ozz::animation::SamplingJob::Context>(skeleton.evaluation.num_joints());
		pose.LocalTransforms.resize(skeleton.evaluation.num_soa_joints());
		pose.ModelSpaceTransforms.resize(skeleton.evaluation.num_joints());
		m_jointMatrices.resize(offset + jointCount);
		pose.JointMatrixOffset = static_cast<std::uint32_t>(offset);
	}

	void AnimationEvaluationStorage::BindSkinningOutputs(std::span<const WorldMeshReadData> meshes, std::span<const MeshInstance> bindings)
	{
		for (std::uint32_t meshIndex = 0; meshIndex < meshes.size(); ++meshIndex)
		{
			if (meshes[meshIndex].Kind != SceneMeshKind::Skeletal)
			{
				continue;
			}
			const auto& mesh = bindings[meshIndex];
			const auto pose = std::ranges::find_if(
				m_poseWork,
				[&](const PoseWorkSlot& work)
				{
					const bool bMatchesSkeleton = work.Skeleton->assetId == mesh.SkeletonAssetId;
					return bMatchesSkeleton && work.Clip.sourceInstanceId == mesh.Source.SourceInstanceId;
				});
			if (pose != m_poseWork.end())
			{
				if (pose->JointMatrixOffset == InvalidJointOffset)
				{
					BindPoseOutput(*pose);
				}
				m_skinningBindings.push_back({meshIndex, static_cast<std::size_t>(pose - m_poseWork.begin())});
			}
		}
	}

	bool AnimationEvaluationStorage::EvaluatePose(PoseWorkSlot& pose)
	{
		const auto& clip = pose.Clip;
		const auto& skeleton = *pose.Skeleton;
		if (!std::isfinite(pose.TimeSeconds))
		{
			return false;
		}
		ozz::animation::SamplingJob sampling;
		sampling.animation = &clip.animation;
		sampling.context = pose.Context.get();
		sampling.ratio = clip.durationSeconds > 0.0f ? std::clamp(pose.TimeSeconds / clip.durationSeconds, 0.0f, 1.0f) : 0.0f;
		sampling.output = ozz::make_span(pose.LocalTransforms);
		ozz::animation::LocalToModelJob hierarchy;
		hierarchy.skeleton = &skeleton.evaluation;
		hierarchy.input = ozz::make_span(pose.LocalTransforms);
		hierarchy.output = ozz::make_span(pose.ModelSpaceTransforms);
		if (!sampling.Run() || !hierarchy.Run())
		{
			return false;
		}
		// Workers own disjoint palette ranges in the already allocated buffer.
		const auto matrices = std::span(m_jointMatrices).subspan(pose.JointMatrixOffset, skeleton.joints.size());
		for (std::size_t index = 0; index < matrices.size(); ++index)
		{
			const auto& joint = skeleton.joints[index];
			const auto& model = pose.ModelSpaceTransforms[joint.evaluationJointIndex];
			DirectX::XMFLOAT4X4 rowModel;
			for (int row = 0; row < 4; ++row)
			{
				ozz::math::StorePtrU(model.cols[row], rowModel.m[row]);
			}
			const auto inverseBind = DirectX::XMLoadFloat4x4(&joint.inverseBindMatrix);
			const auto modelTransform = DirectX::XMLoadFloat4x4(&rowModel);
			const auto palette = DirectX::XMMatrixMultiply(inverseBind, modelTransform);
			DirectX::XMStoreFloat4x4(&matrices[index], palette);
		}
		return true;
	}

	bool AnimationEvaluationStorage::Evaluate(std::uint32_t begin, std::uint32_t end, float deltaSeconds)
	{
		for (auto& work : std::span(m_poseWork).subspan(begin, end - begin))
		{
			if (work.JointMatrixOffset == InvalidJointOffset)
			{
				continue;
			}
			const float duration = work.Clip.durationSeconds;
			if (duration > 0.0f)
			{
				work.TimeSeconds = std::fmod(work.TimeSeconds + deltaSeconds, duration);
			}
			if (!EvaluatePose(work))
			{
				return false;
			}
		}
		return true;
	}

	void AnimationEvaluationStorage::BuildSkinningSubmission(std::uint32_t sceneIdentity, RenderSceneDynamicData& dynamic) const
	{
		dynamic.JointMatrices = m_jointMatrices;
		dynamic.JointMatrixRanges.reserve(m_skinningBindings.size());
		for (const auto& binding : m_skinningBindings)
		{
			const auto& pose = m_poseWork[binding.PoseIndex];
			dynamic.JointMatrixRanges.push_back(
				{
					.Object = RenderObjectId::FromParts(binding.MeshIndex, sceneIdentity),
					.JointMatrixOffset = pose.JointMatrixOffset,
					.JointMatrixCount = static_cast<std::uint32_t>(pose.Skeleton->joints.size())
				});
		}
	}
}
