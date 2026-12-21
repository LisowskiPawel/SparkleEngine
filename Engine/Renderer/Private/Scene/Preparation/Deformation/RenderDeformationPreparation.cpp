#include "Scene/Preparation/Deformation/RenderDeformationPreparation.h"

#include "Scene/RenderScene.h"
#include "Scene/Preparation/Geometry/RenderPrimitivePreparation.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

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

		if (currentMatrices.size() > (std::numeric_limits<std::uint32_t>::max)() - jointMatrixCount)
		{
			throw std::length_error("Visible joint matrices exceed the render palette range.");
		}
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
		std::ranges::copy(range.Current, current.subspan(begin, count).begin());
		std::ranges::copy(range.Previous, previous.subspan(begin, count).begin());
	}
}
