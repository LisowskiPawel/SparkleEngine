#pragma once

#include "RHI/Public/Frame/RhiFrameConstants.h"
#include "Scene/GpuScene/PersistentStructuredBuffer.h"
#include "Scene/GpuScene/RenderSceneGpuBindings.h"

#include <array>
#include <span>
#include <vector>

class RhiResourceService;
class RenderGpuGeometryState;
struct PreparedRenderScene;

class RenderGpuGeometryBuffers final
{
public:
	explicit RenderGpuGeometryBuffers(RhiResourceService& resources) noexcept;
	RenderSceneGpuGeometryBindings Update(const RenderGpuGeometryState& geometry, const PreparedRenderScene& preparedScene, std::span<const std::uint32_t> rasterInstanceSlots, std::uint32_t frameIndex);
	void Reset() noexcept;

private:
	struct FrameStorage final
	{
		PersistentStructuredBuffer MeshInstances;
		PersistentStructuredBuffer MeshInstanceSlots;
		PersistentStructuredBuffer JointMatrices;
		PersistentStructuredBuffer PreviousJointMatrices;
		std::uint64_t MeshInstanceRevision = 0u;
	};

	RhiResourceService& m_resourceService;
	std::vector<StructuredBufferElementRange> m_writeRanges;
	std::array<FrameStorage, RhiFrameConstants::MaxFrameSlotCount> m_frames;
};
