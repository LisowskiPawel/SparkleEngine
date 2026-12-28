// Decides which of the frame's mesh instances a view draws, and whether each draws as opaque, alpha tested or blended.

#pragma once

#include <DirectXMath.h>

#include <cstdint>
#include <vector>

class TaskLanes;
struct RenderSceneFrame;

enum class MeshInstanceViewRelevance : std::uint8_t
{
	Opaque,
	AlphaTested,
	Blended,
	Rejected
};

// Writes one relevance per mesh instance of the scene, in the same order.
void EvaluateMeshInstanceVisibility(const TaskLanes& tasks, const DirectX::XMFLOAT4X4& worldToClip, const RenderSceneFrame& scene, std::vector<MeshInstanceViewRelevance>& relevance);
