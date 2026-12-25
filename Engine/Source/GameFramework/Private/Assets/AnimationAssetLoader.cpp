#include "PCH.h"

#include "Assets/AnimationAssetLoader.h"
#include "Assets/OzzArchiveInput.h"
#include "Assets/Public/Cooked/CookedAssetAllocationBudget.h"
#include "Animation/AnimationClipResource.h"
#include "Animation/SkeletonResource.h"
#include "Assets/Public/Cooked/CookedAnimationAsset.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <numbers>
#include <vector>

namespace Assets
{
	// Ozz stores vector keys as three half floats and rotation keys as three packed 16-bit words.
	static constexpr std::size_t kKeyValueBytes = 3 * sizeof(std::uint16_t);
	static constexpr std::uint16_t kHalfExponentMask = 0x7c00;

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

	// Ozz packs the largest component index, its sign and the other three components as 15-bit fractions of sqrt(2) / 2.
	static DirectX::XMVECTOR DecodeRotationKey(std::span<const std::uint8_t> values, std::size_t key)
	{
		const auto words = ArchiveElement<std::array<std::uint16_t, 3>>(values, key);
		const std::uint64_t packed = words[0] | std::uint64_t(words[1]) << 16 | std::uint64_t(words[2]) << 32;
		const auto largest = static_cast<std::size_t>(packed & 3);

		std::array<float, 4> components{};
		float remaining = 1.0f;
		std::size_t shift = 3;
		for (std::size_t index = 0; index < components.size(); ++index)
		{
			if (index != largest)
			{
				const float fraction = float((packed >> shift) & 0x7fff) / 32767.0f;
				components[index] = (fraction * 2.0f - 1.0f) * (std::numbers::sqrt2_v<float> / 2.0f);
				remaining -= components[index] * components[index];
				shift += 15;
			}
		}
		if (remaining <= 0.0f)
		{
			InvalidTrack();
		}

		const bool bNegative = (packed & 4) != 0;
		components[largest] = bNegative ? -std::sqrt(remaining) : std::sqrt(remaining);
		return DirectX::XMVectorSet(components[0], components[1], components[2], components[3]);
	}

	static void ValidateRotationKey(std::span<const std::uint8_t> values, std::size_t key, std::uint16_t offset)
	{
		const auto quaternion = DecodeRotationKey(values, key);
		if (offset != 0)
		{
			const auto previousQuaternion = DecodeRotationKey(values, key - offset);
			const auto alignment = DirectX::XMVector4Dot(quaternion, previousQuaternion);
			if (DirectX::XMVectorGetX(alignment) < -0.01f)
			{
				InvalidTrack();
			}
		}
	}

	static void ValidateTrack(Files::BinarySpanReader& reader, std::span<const std::uint8_t> timepoints, std::size_t trackCount, std::vector<bool>& active, bool bRotation)
	{
		const auto timepointCount = timepoints.size() / sizeof(float);
		const bool bWideRatio = timepointCount > (std::numeric_limits<std::uint8_t>::max)();
		const auto keyCount = active.size();
		const auto ratios = reader.ReadArrayBytes(keyCount, bWideRatio ? 2 : 1);
		const auto offsets = reader.ReadArrayBytes(keyCount, sizeof(std::uint16_t));
		if (reader.Read<float>() != 1.0f)
		{
			InvalidTrack();
		}
		const auto values = reader.ReadArrayBytes(keyCount, kKeyValueBytes);
		const auto ratioIndex = [&](std::size_t key) -> std::size_t
		{
			return bWideRatio ? ArchiveElement<std::uint16_t>(ratios, key) : ratios[key];
		};

		std::size_t endedTracks = 0;
		float latestPreviousTime = 0.0f;
		for (std::size_t key = 0; key < keyCount; ++key)
		{
			const auto ratio = ratioIndex(key);
			const auto offset = ArchiveElement<std::uint16_t>(offsets, key);
			if (ratio >= timepointCount)
			{
				InvalidTrack();
			}
			if (key < trackCount)
			{
				if (ratio != 0 || offset != 0)
				{
					InvalidTrack();
				}
			}
			else
			{
				// The initial pair is in track order. Every later link advances one live predecessor.
				const bool bSecondKey = key < trackCount * 2;
				const bool bOffsetValid = offset != 0 && offset <= key;
				if (!bOffsetValid || (bSecondKey && offset != trackCount))
				{
					InvalidTrack();
				}
				const auto previous = key - offset;
				const std::size_t previousRatio = ratioIndex(previous);
				const float previousTime = ArchiveElement<float>(timepoints, previousRatio);
				const float time = ArchiveElement<float>(timepoints, ratio);
				const bool bLivePredecessor = active[previous] && previousTime >= latestPreviousTime;
				if (!bLivePredecessor || time <= previousTime)
				{
					InvalidTrack();
				}
				active[previous] = false;
				latestPreviousTime = previousTime;
				endedTracks += ratio == timepointCount - 1;
			}
			if (bRotation)
			{
				ValidateRotationKey(values, key, offset);
			}
		}
		if (endedTracks != trackCount)
		{
			InvalidTrack();
		}
		if (!bRotation)
		{
			for (std::size_t component = 0; component < values.size() / sizeof(std::uint16_t); ++component)
			{
				const auto half = ArchiveElement<std::uint16_t>(values, component);
				if ((half & kHalfExponentMask) == kHalfExponentMask)
				{
					InvalidTrack();
				}
			}
		}
	}

	static std::span<const std::uint8_t> ReadAnimationTimepoints(Files::BinarySpanReader& reader, std::size_t count, float endRatio)
	{
		const auto timepoints = reader.ReadArrayBytes(count, sizeof(float));
		float previous = ArchiveElement<float>(timepoints, 0);
		if (previous != 0.0f || ArchiveElement<float>(timepoints, count - 1) != endRatio)
		{
			InvalidTrack();
		}
		for (std::size_t index = 1; index < count; ++index)
		{
			const float time = ArchiveElement<float>(timepoints, index);
			if (!(previous <= time))
			{
				InvalidTrack();
			}
			previous = time;
		}
		return timepoints;
	}

	static void ValidateAnimationArchive(std::span<const std::uint8_t> bytes, CookedAssetAllocationBudget& budget, int jointCount, float duration)
	{
		Files::BinarySpanReader reader(bytes);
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
		const bool bMatchesSkeleton = tracks == static_cast<std::uint32_t>(jointCount);
		const bool bValidPlayback = bDurationMatches && bTimepointCountValid;
		const bool bValidTrackHeader = bMatchesSkeleton && nameBytes < 64;
		if (!bValidPlayback || !bValidTrackHeader)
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
		budget.Reserve((maxKeys + 63) / 64, sizeof(std::uint64_t));
		active.reserve(maxKeys);
		for (std::size_t component = 0; component < keyCounts.size(); ++component)
		{
			const auto count = keyCounts[component];
			if (count < paddedTracks * 2)
			{
				InvalidTrack();
			}
			active.assign(count, true);
			ValidateTrack(reader, timepoints, paddedTracks, active, component == 1);
			budget.Reserve(count, ratioSize + sizeof(std::uint16_t) + kKeyValueBytes);
		}
		if (reader.GetRemainingByteCount() != 0)
		{
			throw Diagnostics::Error("Cooked Ozz animation contains unexpected trailing bytes.");
		}
		budget.Reserve(nameBytes + 1 + timepointCount * sizeof(float));
	}

	AnimationClipResource AnimationAssetLoader::Load(std::span<const std::uint8_t> bytes, std::span<const SkeletonResource> skeletons, CookedAssetAllocationBudget& budget)
	{
		Files::BinarySpanReader reader(bytes);
		const auto header = reader.Read<CookedAnimationAssetHeader>();
		const bool bValidDuration = std::isfinite(header.durationSeconds) && header.durationSeconds >= 0.0f;
		if (!header.fileHeader.HasMagic(kCookedAnimationAssetMagic) || !bValidDuration)
		{
			throw Diagnostics::Error("Invalid cooked animation header or duration; recook the asset.");
		}
		const auto skeleton = std::ranges::find(skeletons, header.targetSkeletonAssetId, &SkeletonResource::assetId);
		if (skeleton == skeletons.end())
		{
			throw Diagnostics::Error("Animation preview target skeleton was not loaded with the scene.");
		}

		const auto archiveBytes = reader.ReadBytes(reader.GetRemainingByteCount());
		ValidateAnimationArchive(archiveBytes, budget, skeleton->evaluation.num_joints(), header.durationSeconds);

		const auto skeletonIndex = static_cast<std::size_t>(skeleton - skeletons.begin());
		AnimationClipResource clip{.skeletonIndex = skeletonIndex, .durationSeconds = header.durationSeconds};
		OzzArchiveInput input(archiveBytes);
		ozz::io::IArchive archive(&input);
		archive >> clip.animation;
		return clip;
	}
}
