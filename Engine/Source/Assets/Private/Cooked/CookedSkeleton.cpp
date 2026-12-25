// Owns the stored form of a skeleton asset.

#include "Assets/Public/Cooked/CookedAssets.h"

#include "Assets/Public/AssetLoadBudget.h"
#include "Cooked/CookedFormat.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinaryFileWriter.h"

namespace Assets
{
	static constexpr std::uint32_t kSkeletonMagic = 0x4B535A4Fu; // OZSK

	SkeletonAsset ReadSkeleton(std::span<const std::uint8_t> bytes, AssetLoadBudget& budget)
	{
		Files::BinarySpanReader reader(bytes);
		RequireMagic(reader, kSkeletonMagic, "skeleton");
		const auto jointCount = reader.Read<std::uint32_t>();
		if (jointCount == 0 || jointCount > kMaxAnimationEvaluationJoints)
		{
			throw Diagnostics::Error("Cooked skeleton joint count is outside the supported range; recook the asset.");
		}

		budget.Reserve(jointCount, sizeof(SkeletonJoint));
		SkeletonAsset skeleton;
		skeleton.joints = reader.ReadArray<SkeletonJoint>(jointCount);
		skeleton.ozzArchive = reader.ReadBytes(reader.GetRemainingByteCount());
		return skeleton;
	}

	void WriteSkeleton(const std::filesystem::path& path, const SkeletonAsset& skeleton)
	{
		Files::BinaryFileWriter output(path);
		output.WriteValue(kSkeletonMagic);
		output.WriteValue(GetCount(skeleton.joints.size(), "skeleton"));
		output.WriteArray(skeleton.joints);
		output.WriteBytes(skeleton.ozzArchive.data(), skeleton.ozzArchive.size());
		output.Close();
	}
}
