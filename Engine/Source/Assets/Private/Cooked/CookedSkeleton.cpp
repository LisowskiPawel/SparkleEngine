// Owns the stored form of a skeleton asset.

#include "Assets/Public/Cooked/CookedAssets.h"

#include "Cooked/CookedFormat.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinaryFileWriter.h"

namespace Assets
{
	static constexpr std::uint32_t kSkeletonMagic = 0x4B535A4Fu; // OZSK

	SkeletonAsset ReadSkeleton(std::span<const std::uint8_t> bytes)
	{
		Files::BinarySpanReader reader(bytes);
		RequireMagic(reader, kSkeletonMagic, "skeleton");
		const auto jointCount = reader.Read<std::uint32_t>();
		const bool bInvalidJointCount = jointCount == 0 || jointCount > kMaxAnimationEvaluationJoints;
		if (bInvalidJointCount)
		{
			throw Diagnostics::Error("Cooked skeleton joint count is outside the supported range; recook the asset.");
		}

		SkeletonAsset skeleton;
		skeleton.Joints = reader.ReadArray<SkeletonJoint>(jointCount);

		const auto remainingByteCount = reader.GetRemainingByteCount();
		skeleton.OzzArchive = reader.ReadBytes(remainingByteCount);
		return skeleton;
	}

	void WriteSkeleton(const std::filesystem::path& path, const SkeletonAsset& skeleton)
	{
		Files::BinaryFileWriter output(path);
		output.WriteValue(kSkeletonMagic);
		const auto jointCount = GetCount(skeleton.Joints.size(), "skeleton");
		output.WriteValue(jointCount);
		output.WriteArray(skeleton.Joints);

		auto* const ozzArchiveData = skeleton.OzzArchive.data();
		const auto ozzArchiveSize = skeleton.OzzArchive.size();
		output.WriteBytes(ozzArchiveData, ozzArchiveSize);
		output.Close();
	}
}
