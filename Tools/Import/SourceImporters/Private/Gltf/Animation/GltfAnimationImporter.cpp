#include "PCH.h"

#include "Gltf/Animation/GltfAnimationImporter.h"
#include "Gltf/Animation/GltfAnimationSampler.h"
#include "Core/Public/Diagnostics/Error.h"

#include <cgltf.h>

#include <algorithm>
#include <format>
#include <limits>
#include <string>
#include <vector>

namespace GltfAnimationImporter
{
	static ImportedAnimationTargetPath ToImportedTargetPath(cgltf_animation_path_type path) noexcept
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
				return ImportedAnimationTargetPath::Unknown;
		}
	}

	static void ImportChannel(
	    const cgltf_data& data,
	    const cgltf_animation& animation,
	    const cgltf_animation_channel& channel,
	    std::size_t channelIndex,
	    const ImportedScene& importedScene,
	    std::vector<ImportedAnimationTargetPath>& samplerTargetPaths,
	    ImportedAnimationClip& clip)
	{
		const ImportedAnimationTargetPath targetPath = ToImportedTargetPath(channel.target_path);
		const cgltf_size samplerIndex = channel.sampler != nullptr ? cgltf_animation_sampler_index(&animation, channel.sampler) : animation.samplers_count;
		const bool bInvalidSampler = samplerIndex >= clip.samplers.size() || samplerIndex > (std::numeric_limits<std::uint32_t>::max)();
		const bool bInvalidTarget = targetPath == ImportedAnimationTargetPath::Unknown || channel.target_node == nullptr;

		if (bInvalidSampler || bInvalidTarget)
		{
			throw Diagnostics::Error(std::format("glTF animation channel {} has an invalid target or sampler.", channelIndex));
		}
		if (samplerTargetPaths[samplerIndex] != ImportedAnimationTargetPath::Unknown && samplerTargetPaths[samplerIndex] != targetPath)
		{
			throw Diagnostics::Error(std::format("glTF animation channel {} reuses a sampler for another target path.", channelIndex));
		}
		samplerTargetPaths[samplerIndex] = targetPath;

		if (clip.samplers[samplerIndex].keyframes.empty())
		{
			clip.samplers[samplerIndex] = GltfAnimationSampler::Import(*channel.sampler, targetPath, clip.durationSeconds);
		}

		const std::uint32_t targetNodeIndex = static_cast<std::uint32_t>(cgltf_node_index(&data, channel.target_node));
		const auto [targetSkeletonIndex, targetJointIndex] = importedScene.FindSkeletonJointForNode(targetNodeIndex);
		if (targetSkeletonIndex == kInvalidImportedSkeletonIndex || targetJointIndex == (std::numeric_limits<std::uint32_t>::max)())
		{
			throw Diagnostics::Error(std::format("glTF animation channel {} is not owned by an imported skeleton.", channelIndex));
		}
		if (clip.targetSkeletonIndex != kInvalidImportedSkeletonIndex && clip.targetSkeletonIndex != targetSkeletonIndex)
		{
			throw Diagnostics::Error(std::format("glTF animation channel {} targets another skeleton.", channelIndex));
		}
		clip.targetSkeletonIndex = targetSkeletonIndex;

		const bool bDuplicateAnimationChannel = std::any_of(
		    clip.channels.begin(),
		    clip.channels.end(),
		    [targetPath, targetNodeIndex](const ImportedAnimationChannel& importedChannel) { return importedChannel.targetPath == targetPath && importedChannel.targetNodeIndex == targetNodeIndex; });

		if (bDuplicateAnimationChannel)
		{
			throw Diagnostics::Error(std::format("glTF animation channel {} duplicates an existing target path.", channelIndex));
		}

		clip.channels.push_back(
		    ImportedAnimationChannel{.targetPath = targetPath, .targetNodeIndex = targetNodeIndex, .targetJointIndex = targetJointIndex, .samplerIndex = static_cast<std::uint32_t>(samplerIndex)});
	}

	ImportedAnimationClip ImportRequiredAnimation(const cgltf_data& data, RequiredSourceAnimation required, const ImportedScene& importedScene)
	{
		const auto requiredName = required.name.empty() ? std::string_view("<unnamed>") : required.name;
		const cgltf_animation* selected = required.sourceIndex < data.animations_count ? &data.animations[required.sourceIndex] : nullptr;
		if (selected == nullptr || required.name != (selected->name != nullptr ? selected->name : ""))
		{
			throw Diagnostics::Error(std::format("glTF source did not contain required animation '{}' at source index {}.", requiredName, required.sourceIndex));
		}
		if (importedScene.skeletons.empty())
		{
			throw Diagnostics::Error(std::format("glTF animation '{}' at source index {} has no imported skeleton.", requiredName, required.sourceIndex));
		}
		const auto& animation = *selected;
		if (animation.channels_count != required.channelCount || animation.channels_count == 0)
		{
			throw Diagnostics::Error(
			    std::format("glTF animation '{}' at source index {} requires {} channels but has {}.", requiredName, required.sourceIndex, required.channelCount, animation.channels_count));
		}

		ImportedAnimationClip clip;
		clip.name = required.name;
		clip.sourceAnimationIndex = required.sourceIndex;
		clip.samplers.resize(animation.samplers_count);
		clip.channels.reserve(animation.channels_count);
		std::vector<ImportedAnimationTargetPath> samplerTargetPaths(animation.samplers_count, ImportedAnimationTargetPath::Unknown);

		for (cgltf_size channelIndex = 0; channelIndex < animation.channels_count; ++channelIndex)
		{
			ImportChannel(data, animation, animation.channels[channelIndex], channelIndex, importedScene, samplerTargetPaths, clip);
		}

		return clip;
	}
}
