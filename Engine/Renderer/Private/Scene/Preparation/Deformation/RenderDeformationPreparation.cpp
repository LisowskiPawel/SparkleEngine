#include "Scene/Preparation/Deformation/RenderDeformationPreparation.h"

#include "Scene/RenderScene.h"
#include "Rendering/RenderSceneDynamicData.h"
#include "Scene/Preparation/Geometry/RenderPrimitivePreparation.h"

#include <algorithm>

void PrepareRenderDeformation(const RenderScene& scene, std::span<ResolvedRenderPrimitive> primitives, RenderDeformationWork& work)
{
	const auto jointMatrices = scene.GetJointMatrices();
	std::size_t jointMatrixCount = 0u;
	std::size_t primitiveIndex = 0u;
	for (const RenderJointMatrixRange& range : scene.GetJointMatrixRanges())
	{
		while (primitiveIndex < primitives.size() && primitives[primitiveIndex].Object < range.Object)
		{
			++primitiveIndex;
		}

		const bool bHasPrimitive = primitiveIndex < primitives.size() && primitives[primitiveIndex].Object == range.Object;
		const bool bHasSkin = bHasPrimitive && primitives[primitiveIndex].Draw.Skinning.SkeletonAssetId != Assets::InvalidCookedAssetId;
		if (!bHasSkin || range.JointMatrixCount == 0)
		{
			continue;
		}

		ResolvedRenderPrimitive& target = primitives[primitiveIndex];
		const std::span<const DirectX::XMFLOAT4X4> currentMatrices = jointMatrices.subspan(range.JointMatrixOffset, range.JointMatrixCount);
		const std::span<const DirectX::XMFLOAT4X4> history = scene.FindPreviousJointMatrices(range.Object);
		const std::span<const DirectX::XMFLOAT4X4> previousMatrices = history.size() == currentMatrices.size() ? history : currentMatrices;

		target.Draw.Skinning.JointMatrixOffset = static_cast<std::uint32_t>(jointMatrixCount);

		work.JointMatrixCopyRanges.push_back(
			RenderJointMatrixCopyRange{.Object = range.Object, .OutputOffset = static_cast<std::uint32_t>(jointMatrixCount), .Current = currentMatrices, .Previous = previousMatrices});

		jointMatrixCount += currentMatrices.size();
	}

	work.JointMatrices.resize(jointMatrixCount);
	work.PreviousJointMatrices.resize(jointMatrixCount);
}

void CopyRenderJointMatrixRanges(std::span<const RenderJointMatrixCopyRange> ranges, std::span<DirectX::XMFLOAT4X4> current, std::span<DirectX::XMFLOAT4X4> previous) noexcept
{
	for (const RenderJointMatrixCopyRange& range : ranges)
	{
		const std::size_t begin = range.OutputOffset;
		const std::size_t count = range.Current.size();
		if (begin > current.size() || count > current.size() - begin || begin > previous.size() || count > previous.size() - begin)
		{
			continue;
		}

		std::copy(range.Current.begin(), range.Current.end(), current.begin() + begin);
		std::copy(range.Previous.begin(), range.Previous.end(), previous.begin() + begin);
	}
}
