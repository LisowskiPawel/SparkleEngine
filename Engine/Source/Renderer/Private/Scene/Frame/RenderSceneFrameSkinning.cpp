// Gives every skinned mesh instance of a frame its current and previous joint matrices.

#include "Scene/Frame/RenderSceneFrameSkinning.h"

#include "Assets/Public/AssetId.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Platform/Public/Threading/ParallelFor.h"
#include "Platform/Public/Threading/TaskLanes.h"
#include "Scene/Frame/RenderSceneFrame.h"
#include "Scene/RenderScene.h"

#include <algorithm>
#include <limits>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderSceneFrameSkinningLogger, "Renderer.RenderSceneFrameSkinning");

void AssignJointMatrixRanges(const RenderScene& scene, RenderSceneFrame& frame, std::vector<JointMatrixCopy>& copies)
{
	copies.clear();
	const std::span<const DirectX::XMFLOAT4X4> sceneJointMatrices = scene.GetJointMatrices();
	std::size_t frameJointMatrixCount = 0u;
	std::size_t instanceIndex = 0u;
	for (const RenderJointMatrixRange& range : scene.GetJointMatrixRanges())
	{
		// Ranges and mesh instances are both ordered by object slot.
		while (instanceIndex < frame.MeshInstances.size() && frame.MeshInstances[instanceIndex].Object < range.Object)
		{
			++instanceIndex;
		}

		const bool bHasInstance = instanceIndex < frame.MeshInstances.size() && frame.MeshInstances[instanceIndex].Object == range.Object;
		const bool bHasSkin = bHasInstance && frame.MeshInstances[instanceIndex].SkeletonAssetId != Assets::InvalidAssetId;
		const bool bSkipSkinning = !bHasSkin || range.JointMatrixCount == 0;
		if (bSkipSkinning)
		{
			continue;
		}

		const std::span<const DirectX::XMFLOAT4X4> current = sceneJointMatrices.subspan(range.JointMatrixOffset, range.JointMatrixCount);
		const std::span<const DirectX::XMFLOAT4X4> rendered = scene.FindPreviousJointMatrices(range);
		const std::span<const DirectX::XMFLOAT4X4> previous = rendered.size() == current.size() ? rendered : current;
		const bool bCurrentSizeAboveLimit = current.size() > (std::numeric_limits<std::uint32_t>::max)() - frameJointMatrixCount;
		if (bCurrentSizeAboveLimit)
		{
			Diagnostics::Fatal(g_renderSceneFrameSkinningLogger, __FILE__, __LINE__, "The frame's joint matrices exceed the range a mesh instance can address.");
		}

		const std::uint32_t frameOffset = static_cast<std::uint32_t>(frameJointMatrixCount);
		frame.MeshInstances[instanceIndex].JointMatrixOffset = frameOffset;
		copies.push_back({.FrameOffset = frameOffset, .Current = current, .Previous = previous});
		frameJointMatrixCount += current.size();
	}

	frame.JointMatrices.resize(frameJointMatrixCount);
	frame.PreviousJointMatrices.resize(frameJointMatrixCount);
}

void CopyJointMatrices(const TaskLanes& tasks, std::span<const JointMatrixCopy> copies, RenderSceneFrame& frame)
{
	const std::uint32_t copyCount = static_cast<std::uint32_t>(copies.size());
	constexpr std::uint32_t minimumCopiesPerTask = 64u;
	auto* const frameCritical = tasks.GetFrameCritical();
	ParallelFor(
		frameCritical,
		copyCount,
		minimumCopiesPerTask,
		[copies, &frame](std::uint32_t begin, std::uint32_t end)
		{
			for (const JointMatrixCopy& copy : copies.subspan(begin, end - begin))
			{
				std::ranges::copy(copy.Current, frame.JointMatrices.begin() + copy.FrameOffset);
				std::ranges::copy(copy.Previous, frame.PreviousJointMatrices.begin() + copy.FrameOffset);
			}
		});
}
