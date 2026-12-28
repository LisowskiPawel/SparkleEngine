// Derives the scene one frame renders from the render thread's scene.

#pragma once

#include "Scene/Frame/RenderSceneFrameSkinning.h"

#include <vector>

class GpuMeshCache;
class RenderScene;
class TaskLanes;
class TextureCache;
struct RenderSceneFrame;

class RenderSceneFrameBuilder final
{
public:
	RenderSceneFrameBuilder(const TaskLanes& tasks, const GpuMeshCache& meshes, const TextureCache& textures) noexcept;

	void Build(RenderScene& scene, RenderSceneFrame& frame);

private:
	const TaskLanes& m_tasks;
	const GpuMeshCache& m_meshes;
	const TextureCache& m_textures;

	// Kept between frames so a frame reuses the previous frame's allocations.
	std::vector<JointMatrixCopy> m_jointMatrixCopies;
};
