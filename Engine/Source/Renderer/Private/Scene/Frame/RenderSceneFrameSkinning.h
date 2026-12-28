// Gives every skinned mesh instance of a frame its current and previous joint matrices.

#pragma once

#include <DirectXMath.h>

#include <cstdint>
#include <span>
#include <vector>

class RenderScene;
class TaskLanes;
struct RenderSceneFrame;

struct JointMatrixCopy final
{
	std::uint32_t FrameOffset = 0u;
	std::span<const DirectX::XMFLOAT4X4> Current;
	std::span<const DirectX::XMFLOAT4X4> Previous;
};

void AssignJointMatrixRanges(const RenderScene& scene, RenderSceneFrame& frame, std::vector<JointMatrixCopy>& copies);

// Few copies run on the calling thread; many are split among the frame's worker threads.
void CopyJointMatrices(const TaskLanes& tasks, std::span<const JointMatrixCopy> copies, RenderSceneFrame& frame);
