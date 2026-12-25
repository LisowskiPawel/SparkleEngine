// Bakes one imported animation channel into an Ozz joint track sampled for preview playback.

#include "Animation/AnimationPreviewBaker.h"

#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <cmath>

struct AnimationPreviewKeyWriter final
{
	ozz::animation::offline::RawAnimation::JointTrack& track;
	ImportedAnimationTargetPath path;
	float duration;
	float inverseDuration;
	float previousRatio = -1.0f;
	std::size_t sampleCount = 0;

	void Append(float time, DirectX::XMVECTOR value)
	{
		const float ratio = time * inverseDuration;
		const bool bCollapsedStart = time > 0.0f && ratio <= 0.0f;
		const bool bCollapsedEnd = time < duration && ratio >= 1.0f;
		if (ratio <= previousRatio || bCollapsedStart || bCollapsedEnd)
		{
			throw Diagnostics::Error("Animation preview time normalization merges samples or loses a clip boundary; shorten or rebake the clip.");
		}
		if (path == ImportedAnimationTargetPath::Rotation)
		{
			value = PrepareRotation(value);
		}

		DirectX::XMFLOAT4 components;
		DirectX::XMStoreFloat4(&components, value);
		for (float component : {components.x, components.y, components.z, components.w})
		{
			if (!std::isfinite(component) || std::abs(component) > 65504.0f)
			{
				throw Diagnostics::Error("Animation preview contains non-finite or out-of-range skeletal values; rescale or bake the source asset.");
			}
		}
		if (path == ImportedAnimationTargetPath::Rotation)
		{
			track.rotations.push_back({time, {components.x, components.y, components.z, components.w}});
		}
		else if (path == ImportedAnimationTargetPath::Translation)
		{
			track.translations.push_back({time, {components.x, components.y, components.z}});
		}
		else
		{
			track.scales.push_back({time, {components.x, components.y, components.z}});
		}
		previousRatio = ratio;
		++sampleCount;
	}

	// Ozz interpolates raw components, so adjacent keys must share a hemisphere.
	DirectX::XMVECTOR PrepareRotation(DirectX::XMVECTOR value) const
	{
		const float lengthSquared = DirectX::XMVectorGetX(DirectX::XMVector4LengthSq(value));
		if (!std::isfinite(lengthSquared) || lengthSquared < 1.0e-12f)
		{
			throw Diagnostics::Error("Animation preview has a degenerate rotation; bake the source animation before export.");
		}
		value = DirectX::XMQuaternionNormalize(value);
		if (track.rotations.empty())
		{
			return value;
		}
		const auto& previous = track.rotations.back().value;
		const auto previousRotation = DirectX::XMVectorSet(previous.x, previous.y, previous.z, previous.w);
		const bool bOppositeHemisphere = DirectX::XMVectorGetX(DirectX::XMVector4Dot(previousRotation, value)) < 0.0f;
		return bOppositeHemisphere ? DirectX::XMVectorNegate(value) : value;
	}
};

// Ozz samples rotations with normalized lerp. Subdivide the authored spherical arc to bound that approximation.
static void AppendRotationArc(const ImportedAnimationKeyframe& left, const ImportedAnimationKeyframe& right, AnimationPreviewKeyWriter& output)
{
	const auto a = DirectX::XMLoadFloat4(&left.value);
	const auto b = DirectX::XMLoadFloat4(&right.value);
	const float dot = std::clamp(std::abs(DirectX::XMVectorGetX(DirectX::XMVector4Dot(a, b))), 0.0f, 1.0f);
	const double timeSteps = std::ceil(double(right.timeSeconds - left.timeSeconds) * 60.0);
	const double angularSteps = std::ceil(double(2.0f * std::acos(dot)) / (DirectX::XM_PI / 18.0));
	const double steps = (std::max)({timeSteps, angularSteps, 1.0});
	if (steps > double(kMaxAnimationChannelSamples - output.sampleCount))
	{
		throw Diagnostics::Error("Animation preview exceeds one million samples per channel; shorten or bake the source clip.");
	}
	const auto sampleCount = static_cast<std::uint32_t>(steps);
	for (std::uint32_t sample = 1; sample <= sampleCount; ++sample)
	{
		const float ratio = float(sample) / float(sampleCount);
		const float time = sample == sampleCount ? right.timeSeconds : left.timeSeconds + ratio * (right.timeSeconds - left.timeSeconds);
		output.Append(time, DirectX::XMQuaternionSlerp(a, b, ratio));
	}
}

std::size_t BakeAnimationPreviewTrack(const ImportedAnimationChannel& channel, float durationSeconds, ozz::animation::offline::RawAnimation::JointTrack& track)
{
	const float inverseDuration = 1.0f / (durationSeconds > 0.0f ? durationSeconds : 1.0f);
	if (!std::isfinite(inverseDuration))
	{
		throw Diagnostics::Error("Animation preview duration is too small for normalized sampling; rebake the clip.");
	}

	// Imported channels own checked source times and unit rotations. Validate the generated Ozz ratios as keys are written.
	AnimationPreviewKeyWriter output{track, channel.targetPath, durationSeconds, inverseDuration};
	const auto& first = channel.keyframes.front();
	output.Append(first.timeSeconds, DirectX::XMLoadFloat4(&first.value));
	for (std::size_t index = 1; index < channel.keyframes.size(); ++index)
	{
		const auto& right = channel.keyframes[index];
		if (channel.targetPath == ImportedAnimationTargetPath::Rotation)
		{
			AppendRotationArc(channel.keyframes[index - 1], right, output);
		}
		else
		{
			output.Append(right.timeSeconds, DirectX::XMLoadFloat4(&right.value));
		}
	}
	return output.sampleCount;
}
