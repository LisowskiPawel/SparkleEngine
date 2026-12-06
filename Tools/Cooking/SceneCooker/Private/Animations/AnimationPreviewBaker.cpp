#include "PCH.h"

#include "Animations/AnimationPreviewBaker.h"

#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <cmath>

namespace AnimationPreviewBaker
{
	static DirectX::XMVECTOR EvaluateSegment(
	    const ImportedAnimationSampler& sampler,
	    ImportedAnimationTargetPath path,
	    const ImportedAnimationKeyframe& left,
	    const ImportedAnimationKeyframe& right,
	    float ratio)
	{
		const auto a = DirectX::XMLoadFloat4(&left.value);
		const auto b = DirectX::XMLoadFloat4(&right.value);
		if (sampler.interpolation == ImportedAnimationInterpolation::Step)
		{
			return ratio < 1.0f ? a : b;
		}
		if (sampler.interpolation == ImportedAnimationInterpolation::Linear)
		{
			return path == ImportedAnimationTargetPath::Rotation ? DirectX::XMQuaternionSlerp(a, b, ratio) : DirectX::XMVectorLerp(a, b, ratio);
		}

		const float interval = right.timeSeconds - left.timeSeconds;
		const auto outgoing = DirectX::XMVectorScale(DirectX::XMLoadFloat4(&left.outTangent), interval);
		const auto incoming = DirectX::XMVectorScale(DirectX::XMLoadFloat4(&right.inTangent), interval);
		return DirectX::XMVectorHermite(a, outgoing, b, incoming, ratio);
	}

	struct KeyWriter final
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
				const float lengthSquared = DirectX::XMVectorGetX(DirectX::XMVector4LengthSq(value));
				if (!std::isfinite(lengthSquared) || lengthSquared < 1.0e-12f)
				{
					throw Diagnostics::Error("Animation preview has a degenerate rotation; bake the source animation before export.");
				}
				value = DirectX::XMQuaternionNormalize(value);
				if (!track.rotations.empty())
				{
					const auto& previous = track.rotations.back().value;
					const auto previousRotation = DirectX::XMVectorSet(previous.x, previous.y, previous.z, previous.w);
					if (DirectX::XMVectorGetX(DirectX::XMVector4Dot(previousRotation, value)) < 0.0f)
					{
						value = DirectX::XMVectorNegate(value);
					}
				}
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
	};

	std::size_t BakeTrack(const ImportedAnimationSampler& sampler, ImportedAnimationTargetPath path, float durationSeconds, ozz::animation::offline::RawAnimation::JointTrack& track)
	{
		if (!sampler.IsValid())
		{
			throw Diagnostics::Error("Animation preview has no source samples.");
		}
		const float runtimeDuration = durationSeconds > 0.0f ? durationSeconds : 1.0f;
		const float inverseDuration = 1.0f / runtimeDuration;
		if (!std::isfinite(inverseDuration))
		{
			throw Diagnostics::Error("Animation preview duration is too small for normalized sampling; rebake the clip.");
		}
		const bool bLinearOrStep = sampler.interpolation == ImportedAnimationInterpolation::Linear || sampler.interpolation == ImportedAnimationInterpolation::Step;
		if (!bLinearOrStep && sampler.interpolation != ImportedAnimationInterpolation::CubicSpline)
		{
			throw Diagnostics::Error("Animation preview source interpolation is unsupported.");
		}
		float previousTime = -1.0f;
		for (const auto& key : sampler.keyframes)
		{
			const bool bInvalidTime = !std::isfinite(key.timeSeconds) || key.timeSeconds <= previousTime;
			if (bInvalidTime || key.timeSeconds < 0.0f || key.timeSeconds > durationSeconds)
			{
				throw Diagnostics::Error("Animation preview source times must increase within the clip duration.");
			}
			previousTime = key.timeSeconds;
		}

		KeyWriter output{track, path, durationSeconds, inverseDuration};
		const auto& first = sampler.keyframes.front();
		output.Append(first.timeSeconds, DirectX::XMLoadFloat4(&first.value));
		for (std::size_t index = 1; index < sampler.keyframes.size(); ++index)
		{
			const auto& left = sampler.keyframes[index - 1];
			const auto& right = sampler.keyframes[index];
			const bool bBakeCurve = sampler.interpolation != ImportedAnimationInterpolation::Linear || path == ImportedAnimationTargetPath::Rotation;
			double steps = bBakeCurve ? std::ceil(double(right.timeSeconds - left.timeSeconds) * 60.0) : 1.0;
			if (path == ImportedAnimationTargetPath::Rotation && sampler.interpolation == ImportedAnimationInterpolation::Linear)
			{
				const auto a = DirectX::XMQuaternionNormalize(DirectX::XMLoadFloat4(&left.value));
				const auto b = DirectX::XMQuaternionNormalize(DirectX::XMLoadFloat4(&right.value));
				const float dot = std::clamp(std::abs(DirectX::XMVectorGetX(DirectX::XMVector4Dot(a, b))), 0.0f, 1.0f);
				steps = (std::max) (steps, std::ceil(double(2.0f * std::acos(dot)) / (DirectX::XM_PI / 18.0)));
			}
			steps = (std::max) (steps, 1.0);
			if (steps > 1000000.0 - double(output.sampleCount))
			{
				throw Diagnostics::Error("Animation preview exceeds one million samples per channel; shorten or bake the source clip.");
			}
			const auto sampleCount = static_cast<std::uint32_t>(steps);
			for (std::uint32_t sample = 1; sample <= sampleCount; ++sample)
			{
				const float ratio = float(sample) / float(sampleCount);
				const float time = sample == sampleCount ? right.timeSeconds : left.timeSeconds + ratio * (right.timeSeconds - left.timeSeconds);
				const auto value = EvaluateSegment(sampler, path, left, right, ratio);
				output.Append(time, value);
			}
		}
		return output.sampleCount;
	}
}
