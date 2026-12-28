// Imports the one glTF animation a level requires, checked against the imported skeletons.

#include "Gltf/GltfImporter.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cgltf.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <span>
#include <utility>

static ImportedAnimationTargetPath ReadTargetPath(cgltf_animation_path_type path)
{
	switch (path)
	{
		case cgltf_animation_path_type_translation:
			return ImportedAnimationTargetPath::Translation;
		case cgltf_animation_path_type_rotation:
			return ImportedAnimationTargetPath::Rotation;
		case cgltf_animation_path_type_scale:
			return ImportedAnimationTargetPath::Scale;
		default:
			throw Diagnostics::Error("unsupported target path");
	}
}

static DirectX::XMFLOAT4 ReadVectorKey(const cgltf_accessor& output, std::size_t index, ImportedAnimationTargetPath targetPath)
{
	const auto source = GltfAccessorReader::ReadFloat3(output, index);
	const auto value = targetPath == ImportedAnimationTargetPath::Translation ? GltfCoordinateConverter::ConvertSpatialVector(source) : source;
	DirectX::XMFLOAT4 vectorKey = {value.x, value.y, value.z, 0.0f};
	return vectorKey;
}

static DirectX::XMFLOAT4 ReadRotationKey(const cgltf_accessor& output, std::size_t index)
{
	const auto components = GltfAccessorReader::ReadFloat4(output, index);
	const auto source = GltfCoordinateConverter::ConvertRotationComponents(components);

	const auto rotation = DirectX::XMLoadFloat4(&source);
	const auto rotationLengthSquared = DirectX::XMVector4LengthSq(rotation);
	const float lengthSquared = DirectX::XMVectorGetX(rotationLengthSquared);
	const bool bAbsAboveLimit = std::abs(lengthSquared - 1.0f) > 1.0e-4f;
	if (bAbsAboveLimit)
	{
		const std::string message = std::format("keyframe {} has a non-unit rotation", index);
		throw Diagnostics::Error(message);
	}

	return source;
}

static std::vector<ImportedAnimationKeyframe> ReadKeyframes(const cgltf_animation_sampler& sampler, ImportedAnimationTargetPath targetPath)
{
	const bool bInterpolationDiffers = sampler.interpolation != cgltf_interpolation_type_linear;
	if (bInterpolationDiffers)
	{
		throw Diagnostics::Error("unsupported interpolation; export the required clip with LINEAR interpolation");
	}

	const bool bRotation = targetPath == ImportedAnimationTargetPath::Rotation;
	const bool bCompatibleTypes = sampler.input->type == cgltf_type_scalar && sampler.output->type == (bRotation ? cgltf_type_vec4 : cgltf_type_vec3);
	const bool bSupportedCount = sampler.input->count != 0 && sampler.input->count <= kMaxAnimationChannelSamples;
	const bool bUnsupportedChannel = !bCompatibleTypes || !bSupportedCount;
	if (bUnsupportedChannel)
	{
		throw Diagnostics::Error("incompatible sampler accessors or unsupported key count");
	}

	// cgltf_validate admits equal input and output counts for LINEAR samplers.
	std::vector<ImportedAnimationKeyframe> keyframes(sampler.input->count);
	float previousTime = -1.0f;
	for (std::size_t index = 0; index < keyframes.size(); ++index)
	{
		auto& keyframe = keyframes[index];
		keyframe.TimeSeconds = GltfAccessorReader::ReadFloat(*sampler.input, index);
		const bool bInvalidTime = keyframe.TimeSeconds < 0.0f || keyframe.TimeSeconds <= previousTime;
		if (bInvalidTime)
		{
			const std::string message = std::format("keyframe {} is not strictly time ordered", index);
			throw Diagnostics::Error(message);
		}

		keyframe.Value = bRotation ? ReadRotationKey(*sampler.output, index) : ReadVectorKey(*sampler.output, index, targetPath);
		previousTime = keyframe.TimeSeconds;
	}

	return keyframes;
}

static std::pair<std::uint32_t, std::uint32_t> FindSkeletonJoint(std::span<const ImportedSkeleton> skeletons, std::uint32_t sourceNodeIndex) noexcept
{
	for (std::size_t skeletonIndex = 0; skeletonIndex < skeletons.size(); ++skeletonIndex)
	{
		const auto& joints = skeletons[skeletonIndex].Joints;
		const auto joint = std::ranges::find(joints, sourceNodeIndex, &ImportedJoint::SourceNodeIndex);
		const bool bFoundJoint = joint != joints.end();
		if (bFoundJoint)
		{
			std::pair<std::uint32_t, std::uint32_t> skeletonJoint = {static_cast<std::uint32_t>(skeletonIndex), static_cast<std::uint32_t>(joint - joints.begin())};
			return skeletonJoint;
		}
	}

	std::pair<std::uint32_t, std::uint32_t> resolvedSkeletonJoint = {kInvalidSceneSkeletonIndex, 0};
	return resolvedSkeletonJoint;
}

static void ImportChannel(const cgltf_data& data, const cgltf_animation_channel& source, const ImportedScene& importedScene, ImportedAnimationClip& clip)
{
	const bool bHasTargetNode = static_cast<bool>(source.target_node);
	if (!bHasTargetNode)
	{
		throw Diagnostics::Error("missing target node");
	}

	const auto nodeIndex = cgltf_node_index(&data, source.target_node);
	const auto targetNodeIndex = static_cast<std::uint32_t>(nodeIndex);
	const auto [skeletonIndex, jointIndex] = FindSkeletonJoint(importedScene.Skeletons, targetNodeIndex);
	const bool bOtherSkeleton = clip.TargetSkeletonIndex != kInvalidSceneSkeletonIndex && clip.TargetSkeletonIndex != skeletonIndex;
	const bool bInvalidSkeleton = skeletonIndex == kInvalidSceneSkeletonIndex || bOtherSkeleton;
	if (bInvalidSkeleton)
	{
		throw Diagnostics::Error("target is not a joint of the animated skeleton");
	}

	clip.TargetSkeletonIndex = skeletonIndex;

	const auto targetPath = ReadTargetPath(source.target_path);
	const bool bDuplicate = std::ranges::any_of(
		clip.Channels,
		[&](const ImportedAnimationChannel& channel)
		{
			const bool bMatches = channel.TargetJointIndex == jointIndex && channel.TargetPath == targetPath;
			return bMatches;
		});
	if (bDuplicate)
	{
		throw Diagnostics::Error("target path is already animated");
	}

	auto keyframes = ReadKeyframes(*source.sampler, targetPath);
	clip.DurationSeconds = (std::max) (clip.DurationSeconds, keyframes.back().TimeSeconds);
	clip.Channels.push_back({jointIndex, targetPath, std::move(keyframes)});
}

ImportedAnimationClip ImportGltfRequiredAnimation(const cgltf_data& data, const RequiredSourceAnimation& required, const ImportedScene& importedScene)
{
	const auto animations = std::span(data.animations, data.animations_count);
	const char* name = required.sourceIndex < animations.size() ? animations[required.sourceIndex].name : nullptr;
	const bool bInvalidAnimation = required.sourceIndex >= animations.size() || required.name != (name ? name : "");
	if (bInvalidAnimation)
	{
		const std::string message = std::format("glTF source does not contain required animation '{}' at source index {}.", required.name, required.sourceIndex);
		throw Diagnostics::Error(message);
	}

	const auto channels = std::span(animations[required.sourceIndex].channels, animations[required.sourceIndex].channels_count);
	const bool bChannelsSizeDiffers = channels.size() != required.channelCount;
	if (bChannelsSizeDiffers)
	{
		const std::string message = std::format("glTF animation '{}' requires {} channels but has {}.", required.name, required.channelCount, channels.size());
		throw Diagnostics::Error(message);
	}

	ImportedAnimationClip clip{.Name = required.name, .SourceAnimationIndex = required.sourceIndex};
	clip.Channels.reserve(channels.size());
	for (const auto& channel : channels)
	{
		try
		{
			ImportChannel(data, channel, importedScene, clip);
		}
		catch (const Diagnostics::Error& error)
		{
			const char* reason = error.what();
			const std::string message = std::format("glTF animation '{}' channel {}: {}.", required.name, clip.Channels.size(), reason);
			throw Diagnostics::Error(message);
		}
	}

	return clip;
}
