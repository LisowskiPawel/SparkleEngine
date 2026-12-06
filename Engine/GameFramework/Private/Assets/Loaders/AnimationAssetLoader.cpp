#include "PCH.h"

#include "Assets/Loaders/AnimationAssetLoader.h"
#include "Assets/Loaders/OzzArchiveInput.h"
#include "Animation/AnimationClipResource.h"
#include "Animation/SkeletonResource.h"
#include "GameFramework/Public/Assets/Cooked/CookedAnimationAsset.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <vector>

namespace Assets
{
	// Ozz serializes primitive arrays contiguously, without alignment padding.
	template <typename T> static T ArchiveElement(std::span<const std::uint8_t> bytes, std::size_t index)
	{
		T value;
		std::memcpy(&value, bytes.data() + index * sizeof(T), sizeof(T));
		return value;
	}

	[[noreturn]] static void InvalidTrack()
	{
		throw Diagnostics::Error("Cooked Ozz animation contains an invalid sampling track.");
	}

	static DirectX::XMVECTOR DecodeRotation(std::span<const std::uint8_t> values, std::size_t key)
	{
		const std::size_t first = key * 3;
		const auto low = ArchiveElement<std::uint16_t>(values, first);
		const auto middle = ArchiveElement<std::uint16_t>(values, first + 1);
		const auto high = ArchiveElement<std::uint16_t>(values, first + 2);
		const std::uint64_t packed = low | (std::uint64_t(middle) << 16) | (std::uint64_t(high) << 32);
		constexpr float kRange = 1.41421356237f;
		std::array<float, 4> rotation;
		float remaining = 1.0f;
		const auto largest = low & 3u;
		unsigned shift = 3;
		for (unsigned component = 0; component < rotation.size(); ++component)
		{
			if (component != largest)
			{
				const float value = static_cast<float>((packed >> shift) & 0x7fffu) * (kRange / 32767.0f) - kRange * 0.5f;
				remaining -= value * value;
				rotation[component] = value;
				shift += 15;
			}
		}
		if (remaining <= 0.0f)
		{
			InvalidTrack();
		}
		rotation[largest] = std::copysign(std::sqrt(remaining), (low & 4u) != 0 ? -1.0f : 1.0f);
		return DirectX::XMVectorSet(rotation[0], rotation[1], rotation[2], rotation[3]);
	}

	static void ValidateKeyValues(std::span<const std::uint8_t> values, std::span<const std::uint8_t> offsets, std::size_t keyCount, bool bRotation)
	{
		if (bRotation)
		{
			for (std::size_t key = 0; key < keyCount; ++key)
			{
				const auto rotation = DecodeRotation(values, key);
				const auto offset = ArchiveElement<std::uint16_t>(offsets, key);
				if (offset != 0 && DirectX::XMVectorGetX(DirectX::XMVector4Dot(rotation, DecodeRotation(values, key - offset))) < -0.01f)
				{
					InvalidTrack();
				}
			}
			return;
		}
		for (std::size_t component = 0; component < keyCount * 3; ++component)
		{
			if ((ArchiveElement<std::uint16_t>(values, component) & 0x7c00u) == 0x7c00u)
			{
				InvalidTrack();
			}
		}
	}

	static void ValidateTrackLinks(std::span<const std::uint8_t> ratios, std::span<const std::uint8_t> offsets, std::span<const float> timepoints, std::size_t trackCount, std::vector<bool>& active)
	{
		const bool bWideRatio = timepoints.size() > (std::numeric_limits<std::uint8_t>::max)();
		const auto ratioIndex = [&](std::size_t key) -> std::size_t
		{
			return bWideRatio ? ArchiveElement<std::uint16_t>(ratios, key) : ratios[key];
		};
		std::size_t endedTracks = 0;
		float latestPreviousTime = 0.0f;
		const auto lastRatio = timepoints.size() - 1;
		for (std::size_t key = 0; key < active.size(); ++key)
		{
			const auto ratio = ratioIndex(key);
			const auto offset = ArchiveElement<std::uint16_t>(offsets, key);
			if (ratio >= timepoints.size())
			{
				InvalidTrack();
			}
			if (key < trackCount)
			{
				if (ratio != 0 || offset != 0)
				{
					InvalidTrack();
				}
				continue;
			}

			// Sampling starts with two keys per padded track. Each later key
			// must advance exactly one current end of a track in previous-time order.
			const bool bSecondKey = key < trackCount * 2;
			if (offset == 0 || offset > key || (bSecondKey && offset != trackCount))
			{
				InvalidTrack();
			}
			const auto previous = key - offset;
			const auto previousRatio = ratioIndex(previous);
			const float previousTime = timepoints[previousRatio];
			if (!active[previous] || previousTime < latestPreviousTime || timepoints[ratio] <= previousTime)
			{
				InvalidTrack();
			}
			active[previous] = false;
			active[key] = true;
			latestPreviousTime = previousTime;
			endedTracks += ratio == lastRatio;
		}
		if (endedTracks != trackCount)
		{
			InvalidTrack();
		}
	}

	static std::vector<float> ReadAnimationTimepoints(CookedAssetByteReader& reader, std::size_t timepointCount, float endRatio)
	{
		auto timepoints = reader.ReadArray<float>(timepointCount);
		const bool bValidTimepoints = std::all_of(timepoints.begin(), timepoints.end(), [endRatio](float ratio) { return ratio >= 0.0f && ratio <= endRatio; });
		const bool bExpectedEndpoints = timepoints.front() == 0.0f && timepoints.back() == endRatio;
		const bool bTimepointsInRange = bValidTimepoints && bExpectedEndpoints;
		const bool bOrdered = bTimepointsInRange && std::is_sorted(timepoints.begin(), timepoints.end());
		if (!bOrdered)
		{
			InvalidTrack();
		}

		return timepoints;
	}

	static void ValidateAnimationArchive(CookedAssetByteReader& reader, CookedAssetAllocationBudget& budget, int jointCount, float duration)
	{
		CheckOzzArchiveHeader<ozz::animation::Animation, 7>(reader);
		const float runtimeDuration = duration > 0.0f ? duration : 1.0f;
		const float inverseDuration = 1.0f / runtimeDuration;
		const auto archivedDuration = reader.Read<float>();
		const auto tracks = reader.Read<std::uint32_t>();
		const auto nameBytes = reader.Read<std::uint32_t>();
		const auto timepointCount = reader.Read<std::uint32_t>();
		const std::array keyCounts{reader.Read<std::uint32_t>(), reader.Read<std::uint32_t>(), reader.Read<std::uint32_t>()};
		const bool bDurationMatches = archivedDuration == runtimeDuration && std::isfinite(inverseDuration);
		const bool bTimepointCountValid = timepointCount >= 2 && timepointCount <= (std::numeric_limits<std::uint16_t>::max)();
		if (!bDurationMatches || tracks != static_cast<std::uint32_t>(jointCount) || nameBytes >= 64 || !bTimepointCountValid)
		{
			throw Diagnostics::Error("Cooked Ozz animation does not match the clip duration or skeleton.");
		}
		for (int index = 0; index < 6; ++index)
		{
			if (reader.Read<std::uint32_t>() != 0)
			{
				throw Diagnostics::Error("Cooked Ozz animation contains unsupported seek tables.");
			}
		}
		const auto name = reader.ReadBytes(nameBytes);
		if (std::find(name.begin(), name.end(), 0) != name.end())
		{
			throw Diagnostics::Error("Cooked Ozz animation contains an invalid name.");
		}

		const float endRatio = runtimeDuration * inverseDuration;
		const auto timepoints = ReadAnimationTimepoints(reader, timepointCount, endRatio);

		const auto paddedTracks = ((tracks + 3) / 4) * 4;
		const auto ratioSize = timepointCount <= (std::numeric_limits<std::uint8_t>::max)() ? 1u : 2u;
		const auto maxKeys = *std::max_element(keyCounts.begin(), keyCounts.end());
		if (maxKeys > kMaxCookedAnimationKeys + paddedTracks * 2)
		{
			throw Diagnostics::Error("Cooked Ozz animation exceeds the supported key capacity.");
		}

		std::vector<bool> active;
		budget.Reserve((maxKeys + 7) / 8);
		active.reserve(maxKeys);
		for (std::size_t component = 0; component < keyCounts.size(); ++component)
		{
			const auto count = keyCounts[component];
			if (count < paddedTracks * 2)
			{
				InvalidTrack();
			}
			const auto ratios = reader.ReadArrayBytes(count, ratioSize);
			const auto offsets = reader.ReadArrayBytes(count, sizeof(std::uint16_t));
			const float seekInterval = reader.Read<float>();
			const auto values = reader.ReadArrayBytes(count, 3 * sizeof(std::uint16_t));
			if (seekInterval != 1.0f)
			{
				InvalidTrack();
			}
			active.assign(count, false);
			std::fill_n(active.begin(), paddedTracks, true);
			ValidateTrackLinks(ratios, offsets, timepoints, paddedTracks, active);
			ValidateKeyValues(values, offsets, count, component == 1);
		}
		if (reader.GetRemainingByteCount() != 0)
		{
			throw Diagnostics::Error("Cooked Ozz animation contains unexpected trailing bytes.");
		}
		budget.Reserve(nameBytes + 1 + timepointCount * sizeof(float));
		for (const auto count : keyCounts)
		{
			budget.Reserve(count, ratioSize + 4 * sizeof(std::uint16_t));
		}
	}

	AnimationClipResource AnimationAssetLoader::Load(
	    std::span<const std::uint8_t> bytes,
	    CookedAssetId animationAssetId,
	    std::span<const SkeletonResource> skeletons,
	    CookedAssetAllocationBudget& budget)
	{
		CookedAssetByteReader reader(bytes, budget);
		const auto header = reader.Read<CookedAnimationAssetHeader>();
		const bool bValidDuration = std::isfinite(header.durationSeconds) && header.durationSeconds >= 0.0f;
		if (!header.fileHeader.HasMagic(kCookedAnimationAssetMagic) || !bValidDuration)
		{
			throw Diagnostics::Error("Invalid cooked animation header or duration; recook the asset.");
		}
		const auto skeleton = std::find_if(skeletons.begin(), skeletons.end(), [&](const auto& entry) { return entry.assetId == header.targetSkeletonAssetId; });
		if (skeleton == skeletons.end())
		{
			throw Diagnostics::Error("Animation preview target skeleton was not loaded with the scene.");
		}

		const auto archiveBytes = reader.ReadBytes(reader.GetRemainingByteCount());
		CookedAssetByteReader preflight(archiveBytes, budget);
		ValidateAnimationArchive(preflight, budget, skeleton->evaluation.num_joints(), header.durationSeconds);

		AnimationClipResource clip{.animationAssetId = animationAssetId, .targetSkeletonAssetId = header.targetSkeletonAssetId, .durationSeconds = header.durationSeconds};
		OzzArchiveInput input(archiveBytes);
		ozz::io::IArchive archive(&input);
		archive >> clip.animation;
		return clip;
	}
}
