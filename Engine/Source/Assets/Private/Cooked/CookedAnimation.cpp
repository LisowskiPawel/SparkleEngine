// Owns the stored form of an animation asset.

#include "Assets/Public/Cooked/CookedAssets.h"

#include "Cooked/CookedFormat.h"
#include "Core/Public/Files/BinaryFileWriter.h"

namespace Assets
{
	static constexpr std::uint32_t kAnimationMagic = 0x4E415A4Fu; // OZAN

	AnimationAsset ReadAnimation(std::span<const std::uint8_t> bytes)
	{
		Files::BinarySpanReader reader(bytes);
		RequireMagic(reader, kAnimationMagic, "animation");

		AnimationAsset animation;
		animation.DurationSeconds = reader.Read<float>();
		animation.TargetSkeletonAssetId = reader.Read<AssetId>();

		const auto remainingByteCount = reader.GetRemainingByteCount();
		animation.OzzArchive = reader.ReadBytes(remainingByteCount);
		return animation;
	}

	void WriteAnimation(const std::filesystem::path& path, const AnimationAsset& animation)
	{
		Files::BinaryFileWriter output(path);
		output.WriteValue(kAnimationMagic);
		output.WriteValue(animation.DurationSeconds);
		output.WriteValue(animation.TargetSkeletonAssetId);

		auto* const ozzArchiveData = animation.OzzArchive.data();
		const auto ozzArchiveSize = animation.OzzArchive.size();
		output.WriteBytes(ozzArchiveData, ozzArchiveSize);
		output.Close();
	}
}
