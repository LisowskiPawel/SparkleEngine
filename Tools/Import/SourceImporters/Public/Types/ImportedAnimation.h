#pragma once

#include <DirectXMath.h>

#include <cstdint>
#include <limits>
#include <string>
#include <vector>

inline constexpr std::size_t kMaxAnimationChannelSamples = 1'000'000;

enum class ImportedAnimationTargetPath : std::uint8_t
{
	Translation = 0,
	Rotation = 1,
	Scale = 2,
	Unknown = 0xFFu,
};

struct ImportedAnimationKeyframe
{
	float timeSeconds = 0.0f;
	DirectX::XMFLOAT4 value = {};
};

struct ImportedAnimationSampler
{
	ImportedAnimationTargetPath targetPath = ImportedAnimationTargetPath::Unknown;
	std::vector<ImportedAnimationKeyframe> keyframes;
};

struct ImportedAnimationChannel
{
	std::uint32_t targetJointIndex = (std::numeric_limits<std::uint32_t>::max)();
	std::uint32_t samplerIndex = (std::numeric_limits<std::uint32_t>::max)();
};

struct ImportedAnimationClip
{
	std::string name;
	std::uint32_t sourceAnimationIndex = 0;
	std::uint32_t targetSkeletonIndex = (std::numeric_limits<std::uint32_t>::max)();
	float durationSeconds = 0.0f;
	std::vector<ImportedAnimationSampler> samplers;
	std::vector<ImportedAnimationChannel> channels;
};
