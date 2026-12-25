// Loads an animation asset into its playable form, rejecting data the animation runtime could not safely accept.

#include "PCH.h"
#include "Animation/AnimationAssetLoader.h"

#include "Animation/OzzArchiveInput.h"
#include "Assets/Public/Cooked/CookedAssets.h"
#include "Core/Public/Diagnostics/Error.h"

#include <ozz/base/io/archive.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <numbers>
#include <vector>

// Ozz stores vector keys as three half floats and rotation keys as three packed 16-bit words.
static constexpr std::size_t kKeyValueBytes = 3 * sizeof(std::uint16_t);
static constexpr std::uint16_t kHalfExponentMask = 0x7c00;
static constexpr std::size_t kRotationComponent = 1;
static constexpr std::uint32_t kOzzAnimationSchema = 7;

static_assert(ozz::io::internal::Version<const ozz::animation::Animation>::kValue == kOzzAnimationSchema, "Update cooked Ozz archive admission for the SDK schema.");

struct AnimationArchiveHeader final
{
	std::uint32_t trackCount = 0;
	std::uint32_t nameBytes = 0;
	std::uint32_t timepointCount = 0;
	// Translation, rotation and scale key counts.
	std::array<std::uint32_t, 3> keyCounts{};
};

// One component's keys as the archive stores them: a time index, a link to the previous key of the track, and a value.
struct AnimationTrackKeys final
{
	std::span<const std::uint8_t> ratios;
	std::span<const std::uint8_t> offsets;
	std::span<const std::uint8_t> values;
	std::size_t count = 0;
	bool bWideRatio = false;
};

// Ozz serializes primitive arrays contiguously, without alignment padding.
static std::uint16_t ReadUInt16(std::span<const std::uint8_t> bytes, std::size_t index)
{
	std::uint16_t value;
	std::memcpy(&value, bytes.data() + index * sizeof(value), sizeof(value));
	return value;
}

static float ReadFloat(std::span<const std::uint8_t> bytes, std::size_t index)
{
	float value;
	std::memcpy(&value, bytes.data() + index * sizeof(value), sizeof(value));
	return value;
}

[[noreturn]] static void InvalidTrack()
{
	throw Diagnostics::Error("Cooked Ozz animation contains an invalid sampling track.");
}

static AnimationArchiveHeader ReadArchiveHeader(Files::BinarySpanReader& reader, int jointCount, float runtimeDuration)
{
	using Tag = ozz::io::internal::Tag<const ozz::animation::Animation>;
	RequireOzzArchiveHeader(reader, {Tag::Get(), Tag::kTagLength}, kOzzAnimationSchema);

	const auto archivedDuration = reader.Read<float>();
	AnimationArchiveHeader header;
	header.trackCount = reader.Read<std::uint32_t>();
	header.nameBytes = reader.Read<std::uint32_t>();
	header.timepointCount = reader.Read<std::uint32_t>();
	for (std::uint32_t& keyCount : header.keyCounts)
	{
		keyCount = reader.Read<std::uint32_t>();
	}

	const bool bDurationMatches = archivedDuration == runtimeDuration && std::isfinite(1.0f / runtimeDuration);
	const bool bTimepointCountValid = header.timepointCount >= 2 && header.timepointCount <= (std::numeric_limits<std::uint16_t>::max)();
	const bool bMatchesSkeleton = header.trackCount == static_cast<std::uint32_t>(jointCount);
	const bool bValidPlayback = bDurationMatches && bTimepointCountValid;
	const bool bValidTrackHeader = bMatchesSkeleton && header.nameBytes < 64;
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

	const auto name = reader.ReadBytes(header.nameBytes);
	if (std::ranges::find(name, 0) != name.end())
	{
		throw Diagnostics::Error("Cooked Ozz animation contains an invalid name.");
	}

	return header;
}

static std::span<const std::uint8_t> ReadTimepoints(Files::BinarySpanReader& reader, std::size_t count, float endRatio)
{
	const auto timepoints = reader.ReadArrayBytes(count, sizeof(float));
	float previous = ReadFloat(timepoints, 0);
	if (previous != 0.0f || ReadFloat(timepoints, count - 1) != endRatio)
	{
		InvalidTrack();
	}

	for (std::size_t index = 1; index < count; ++index)
	{
		const float time = ReadFloat(timepoints, index);
		if (!(previous <= time))
		{
			InvalidTrack();
		}
		previous = time;
	}
	return timepoints;
}

static AnimationTrackKeys ReadTrackKeys(Files::BinarySpanReader& reader, std::size_t keyCount, std::size_t timepointCount)
{
	AnimationTrackKeys keys{.count = keyCount, .bWideRatio = timepointCount > (std::numeric_limits<std::uint8_t>::max)()};
	keys.ratios = reader.ReadArrayBytes(keyCount, keys.bWideRatio ? 2 : 1);
	keys.offsets = reader.ReadArrayBytes(keyCount, sizeof(std::uint16_t));
	if (reader.Read<float>() != 1.0f)
	{
		InvalidTrack();
	}

	keys.values = reader.ReadArrayBytes(keyCount, kKeyValueBytes);
	return keys;
}

static std::size_t GetTimeIndex(const AnimationTrackKeys& keys, std::size_t key)
{
	return keys.bWideRatio ? ReadUInt16(keys.ratios, key) : keys.ratios[key];
}

// Every track starts with a key at time zero. Each later key must follow a key of its track that no other key followed.
static void ValidateKeyLinks(const AnimationTrackKeys& keys, std::span<const std::uint8_t> timepoints, std::size_t trackCount, std::vector<bool>& active)
{
	const auto timepointCount = timepoints.size() / sizeof(float);
	std::size_t endedTracks = 0;
	float latestPreviousTime = 0.0f;
	for (std::size_t key = 0; key < keys.count; ++key)
	{
		const auto timeIndex = GetTimeIndex(keys, key);
		const auto offset = ReadUInt16(keys.offsets, key);
		if (timeIndex >= timepointCount)
		{
			InvalidTrack();
		}
		if (key < trackCount)
		{
			if (timeIndex != 0 || offset != 0)
			{
				InvalidTrack();
			}
			continue;
		}

		// The second key of every track is stored in track order, right after the first keys.
		const bool bSecondKey = key < trackCount * 2;
		const bool bOffsetValid = offset != 0 && offset <= key;
		if (!bOffsetValid || (bSecondKey && offset != trackCount))
		{
			InvalidTrack();
		}

		const auto previous = key - offset;
		const auto previousTimeIndex = GetTimeIndex(keys, previous);
		const float previousTime = ReadFloat(timepoints, previousTimeIndex);
		const float time = ReadFloat(timepoints, timeIndex);
		const bool bLivePredecessor = active[previous] && previousTime >= latestPreviousTime;
		if (!bLivePredecessor || time <= previousTime)
		{
			InvalidTrack();
		}

		active[previous] = false;
		latestPreviousTime = previousTime;
		endedTracks += timeIndex == timepointCount - 1;
	}

	if (endedTracks != trackCount)
	{
		InvalidTrack();
	}
}

// Ozz packs the largest component index, its sign and the other three components as 15-bit fractions of sqrt(2) / 2.
static DirectX::XMVECTOR DecodeRotationKey(std::span<const std::uint8_t> values, std::size_t key)
{
	const std::uint64_t low = ReadUInt16(values, key * 3);
	const std::uint64_t middle = ReadUInt16(values, key * 3 + 1);
	const std::uint64_t high = ReadUInt16(values, key * 3 + 2);
	const std::uint64_t packed = low | middle << 16 | high << 32;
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

// Consecutive rotations of a track must lie on the same quaternion hemisphere.
static void ValidateRotationKeys(const AnimationTrackKeys& keys)
{
	for (std::size_t key = 0; key < keys.count; ++key)
	{
		const auto quaternion = DecodeRotationKey(keys.values, key);
		const auto offset = ReadUInt16(keys.offsets, key);
		if (offset == 0)
		{
			continue;
		}

		const auto previousQuaternion = DecodeRotationKey(keys.values, key - offset);
		const auto alignment = DirectX::XMVector4Dot(quaternion, previousQuaternion);
		if (DirectX::XMVectorGetX(alignment) < -0.01f)
		{
			InvalidTrack();
		}
	}
}

static void ValidateVectorKeys(const AnimationTrackKeys& keys)
{
	const auto componentCount = keys.values.size() / sizeof(std::uint16_t);
	for (std::size_t component = 0; component < componentCount; ++component)
	{
		const auto half = ReadUInt16(keys.values, component);
		if ((half & kHalfExponentMask) == kHalfExponentMask)
		{
			InvalidTrack();
		}
	}
}

static void ValidateTracks(Files::BinarySpanReader& reader, const AnimationArchiveHeader& header, std::span<const std::uint8_t> timepoints, Assets::AssetLoadBudget& budget)
{
	const auto paddedTracks = ((header.trackCount + 3) / 4) * 4;
	const auto ratioSize = header.timepointCount <= (std::numeric_limits<std::uint8_t>::max)() ? 1u : 2u;
	const auto maxKeys = *std::ranges::max_element(header.keyCounts);
	if (maxKeys > Assets::kMaxAnimationKeys + paddedTracks * 2)
	{
		throw Diagnostics::Error("Cooked Ozz animation exceeds the supported key capacity.");
	}

	std::vector<bool> active;
	budget.Reserve((maxKeys + 63) / 64, sizeof(std::uint64_t));
	active.reserve(maxKeys);
	for (std::size_t component = 0; component < header.keyCounts.size(); ++component)
	{
		const auto count = header.keyCounts[component];
		if (count < paddedTracks * 2)
		{
			InvalidTrack();
		}

		active.assign(count, true);
		const auto keys = ReadTrackKeys(reader, count, header.timepointCount);
		ValidateKeyLinks(keys, timepoints, paddedTracks, active);
		if (component == kRotationComponent)
		{
			ValidateRotationKeys(keys);
		}
		else
		{
			ValidateVectorKeys(keys);
		}
		budget.Reserve(count, ratioSize + sizeof(std::uint16_t) + kKeyValueBytes);
	}
}

static void ValidateAnimationArchive(std::span<const std::uint8_t> bytes, Assets::AssetLoadBudget& budget, int jointCount, float duration)
{
	// Ozz plays a clip without duration over one second.
	const float runtimeDuration = duration > 0.0f ? duration : 1.0f;
	const float endRatio = runtimeDuration * (1.0f / runtimeDuration);

	Files::BinarySpanReader reader(bytes);
	const auto header = ReadArchiveHeader(reader, jointCount, runtimeDuration);
	const auto timepoints = ReadTimepoints(reader, header.timepointCount, endRatio);
	ValidateTracks(reader, header, timepoints, budget);
	if (reader.GetRemainingByteCount() != 0)
	{
		throw Diagnostics::Error("Cooked Ozz animation contains unexpected trailing bytes.");
	}

	budget.Reserve(header.nameBytes + 1 + header.timepointCount * sizeof(float));
}

AnimationClipResource LoadAnimationClip(std::span<const std::uint8_t> bytes, std::span<const SkeletonResource> skeletons, Assets::AssetLoadBudget& budget)
{
	const auto asset = Assets::ReadAnimation(bytes);
	if (!std::isfinite(asset.durationSeconds) || asset.durationSeconds < 0.0f)
	{
		throw Diagnostics::Error("Invalid cooked animation duration; recook the asset.");
	}

	const auto skeleton = std::ranges::find(skeletons, asset.targetSkeletonAssetId, &SkeletonResource::assetId);
	if (skeleton == skeletons.end())
	{
		throw Diagnostics::Error("Animation preview target skeleton was not loaded with the scene.");
	}

	ValidateAnimationArchive(asset.ozzArchive, budget, skeleton->evaluation.num_joints(), asset.durationSeconds);

	const auto skeletonIndex = static_cast<std::size_t>(skeleton - skeletons.begin());
	AnimationClipResource clip{.skeletonIndex = skeletonIndex, .durationSeconds = asset.durationSeconds};
	OzzArchiveInput input(asset.ozzArchive);
	ozz::io::IArchive archive(&input);
	archive >> clip.animation;
	return clip;
}
