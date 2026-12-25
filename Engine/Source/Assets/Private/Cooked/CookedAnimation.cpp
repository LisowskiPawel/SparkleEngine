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
		animation.durationSeconds = reader.Read<float>();
		animation.targetSkeletonAssetId = reader.Read<AssetId>();
		animation.ozzArchive = reader.ReadBytes(reader.GetRemainingByteCount());
		return animation;
	}

	void WriteAnimation(const std::filesystem::path& path, const AnimationAsset& animation)
	{
		Files::BinaryFileWriter output(path);
		output.WriteValue(kAnimationMagic);
		output.WriteValue(animation.durationSeconds);
		output.WriteValue(animation.targetSkeletonAssetId);
		output.WriteBytes(animation.ozzArchive.data(), animation.ozzArchive.size());
		output.Close();
	}
}
