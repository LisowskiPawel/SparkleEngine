// Imports the one glTF animation a level requires, checked against the imported skeletons.

#include "Gltf/GltfImporter.h"

#include "Core/Public/Diagnostics/Error.h"

#include <cgltf.h>

#include <algorithm>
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
	return {value.x, value.y, value.z, 0.0f};
}

static DirectX::XMFLOAT4 ReadRotationKey(const cgltf_accessor& output, std::size_t index)
{
	const auto components = GltfAccessorReader::ReadFloat4(output, index);
	const auto source = GltfCoordinateConverter::ConvertRotationComponents(components);
	const auto rotation = DirectX::XMLoadFloat4(&source);
	if (DirectX::XMVectorGetX(DirectX::XMVector4LengthSq(rotation)) <= 1.0e-8f)
	{
		throw Diagnostics::Error(std::format("keyframe {} has a zero-length rotation", index));
	}
	DirectX::XMFLOAT4 value;
	DirectX::XMStoreFloat4(&value, DirectX::XMQuaternionNormalize(rotation));
	return value;
}

static std::vector<ImportedAnimationKeyframe> ReadKeyframes(const cgltf_animation_sampler& sampler, ImportedAnimationTargetPath targetPath)
{
	if (sampler.interpolation != cgltf_interpolation_type_linear)
	{
		throw Diagnostics::Error("unsupported interpolation; export the required clip with LINEAR interpolation");
	}
	const bool bRotation = targetPath == ImportedAnimationTargetPath::Rotation;
	const bool bCompatibleTypes = sampler.input->type == cgltf_type_scalar && sampler.output->type == (bRotation ? cgltf_type_vec4 : cgltf_type_vec3);
	const bool bSupportedCount = sampler.input->count != 0 && sampler.input->count <= kMaxAnimationChannelSamples;
	if (!bCompatibleTypes || !bSupportedCount)
	{
		throw Diagnostics::Error("incompatible sampler accessors or unsupported key count");
	}

	// cgltf_validate admits equal input and output counts for LINEAR samplers.
	std::vector<ImportedAnimationKeyframe> keyframes(sampler.input->count);
	float previousTime = -1.0f;
	for (std::size_t index = 0; index < keyframes.size(); ++index)
	{
		auto& keyframe = keyframes[index];
		keyframe.timeSeconds = GltfAccessorReader::ReadFloat(*sampler.input, index);
		if (keyframe.timeSeconds < 0.0f || keyframe.timeSeconds <= previousTime)
		{
			throw Diagnostics::Error(std::format("keyframe {} is not strictly time ordered", index));
		}
		keyframe.value = bRotation ? ReadRotationKey(*sampler.output, index) : ReadVectorKey(*sampler.output, index, targetPath);
		previousTime = keyframe.timeSeconds;
	}
	return keyframes;
}

static std::pair<std::uint32_t, std::uint32_t> FindSkeletonJoint(std::span<const ImportedSkeleton> skeletons, std::uint32_t sourceNodeIndex) noexcept
{
	for (std::size_t skeletonIndex = 0; skeletonIndex < skeletons.size(); ++skeletonIndex)
	{
		const auto& joints = skeletons[skeletonIndex].joints;
		const auto joint = std::ranges::find(joints, sourceNodeIndex, &ImportedJoint::sourceNodeIndex);
		if (joint != joints.end())
		{
			return {static_cast<std::uint32_t>(skeletonIndex), static_cast<std::uint32_t>(joint - joints.begin())};
		}
	}
	return {kInvalidSceneSkeletonIndex, 0};
}

static void ImportChannel(const cgltf_data& data, const cgltf_animation_channel& source, const ImportedScene& importedScene, ImportedAnimationClip& clip)
{
	if (!source.target_node)
	{
		throw Diagnostics::Error("missing target node");
	}
	const auto targetNodeIndex = static_cast<std::uint32_t>(cgltf_node_index(&data, source.target_node));
	const auto [skeletonIndex, jointIndex] = FindSkeletonJoint(importedScene.skeletons, targetNodeIndex);
	const bool bOtherSkeleton = clip.targetSkeletonIndex != kInvalidSceneSkeletonIndex && clip.targetSkeletonIndex != skeletonIndex;
	if (skeletonIndex == kInvalidSceneSkeletonIndex || bOtherSkeleton)
	{
		throw Diagnostics::Error("target is not a joint of the animated skeleton");
	}
	clip.targetSkeletonIndex = skeletonIndex;

	const auto targetPath = ReadTargetPath(source.target_path);
	const bool bDuplicate = std::ranges::any_of(clip.channels, [&](const ImportedAnimationChannel& channel) { return channel.targetJointIndex == jointIndex && channel.targetPath == targetPath; });
	if (bDuplicate)
	{
		throw Diagnostics::Error("target path is already animated");
	}

	auto keyframes = ReadKeyframes(*source.sampler, targetPath);
	clip.durationSeconds = (std::max) (clip.durationSeconds, keyframes.back().timeSeconds);
	clip.channels.push_back({jointIndex, targetPath, std::move(keyframes)});
}

ImportedAnimationClip ImportGltfRequiredAnimation(const cgltf_data& data, const RequiredSourceAnimation& required, const ImportedScene& importedScene)
{
	const auto animations = std::span(data.animations, data.animations_count);
	const char* name = required.sourceIndex < animations.size() ? animations[required.sourceIndex].name : nullptr;
	if (required.sourceIndex >= animations.size() || required.name != (name ? name : ""))
	{
		throw Diagnostics::Error(std::format("glTF source does not contain required animation '{}' at source index {}.", required.name, required.sourceIndex));
	}
	const auto channels = std::span(animations[required.sourceIndex].channels, animations[required.sourceIndex].channels_count);
	if (channels.size() != required.channelCount)
	{
		throw Diagnostics::Error(std::format("glTF animation '{}' requires {} channels but has {}.", required.name, required.channelCount, channels.size()));
	}

	ImportedAnimationClip clip{.name = required.name, .sourceAnimationIndex = required.sourceIndex};
	clip.channels.reserve(channels.size());
	for (const auto& channel : channels)
	{
		try
		{
			ImportChannel(data, channel, importedScene, clip);
		}
		catch (const Diagnostics::Error& error)
		{
			throw Diagnostics::Error(std::format("glTF animation '{}' channel {}: {}.", required.name, clip.channels.size(), error.what()));
		}
	}
	return clip;
}
