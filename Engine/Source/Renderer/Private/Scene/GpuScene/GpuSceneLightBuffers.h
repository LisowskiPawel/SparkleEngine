#pragma once

#include "RHI/Public/Device/RhiFrameConstants.h"
#include "Scene/GpuScene/PersistentStructuredBuffer.h"
#include "Scene/GpuScene/GpuSceneBuffers.h"

#include <array>

class RhiResourceService;
struct PreparedRenderScene;

class GpuSceneLightBuffers final
{
public:
	explicit GpuSceneLightBuffers(RhiResourceService& resources) noexcept;
	RenderSceneGpuLightingBindings Update(const PreparedRenderScene& preparedScene, std::uint32_t frameIndex);
	void Reset() noexcept;

private:
	struct FrameStorage final
	{
		PersistentStructuredBuffer DirectionalLights;
		PersistentStructuredBuffer PointLights;
		PersistentStructuredBuffer SpotLights;
		PersistentStructuredBuffer RectLights;
	};

	RhiResourceService& m_resourceService;
	std::array<FrameStorage, RhiFrameConstants::MaxFrameSlotCount> m_frames;
};
