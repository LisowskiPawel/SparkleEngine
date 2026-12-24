#pragma once

#include <DirectXMath.h>

#include <limits>
#include <string>
#include <vector>

inline constexpr std::size_t kMaxAnimationChannelSamples = 1'000'000;

enum class ImportedAnimationTargetPath : std::uint8_t
{
	Translation,
	Rotation,
	Scale,
};

struct ImportedAnimationKeyframe
{
	float timeSeconds = 0.0f;
	DirectX::XMFLOAT4 value = {};
};

struct ImportedAnimationChannel
{
	std::uint32_t targetJointIndex = 0;
	ImportedAnimationTargetPath targetPath = ImportedAnimationTargetPath::Translation;
	std::vector<ImportedAnimationKeyframe> keyframes;
};

struct ImportedAnimationClip
{
	std::string name;
	std::uint32_t sourceAnimationIndex = 0;
	std::uint32_t targetSkeletonIndex = (std::numeric_limits<std::uint32_t>::max)();
	float durationSeconds = 0.0f;
	std::vector<ImportedAnimationChannel> channels;
};
