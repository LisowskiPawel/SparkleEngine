// The scene's lights as the per-frame GPU tables the lighting shaders read.

#pragma once

#include "RHI/Public/Core/RhiCapabilities.h"
#include "Scene/GpuScene/GpuSceneBuffers.h"
#include "Scene/GpuScene/PersistentStructuredBuffer.h"

#include <array>
#include <cstddef>
#include <span>
#include <string_view>
#include <vector>

struct RenderLightRows;

class GpuSceneLightBuffers final
{
public:
	explicit GpuSceneLightBuffers(RhiResourceAllocator& resources) noexcept;

	GpuSceneLightBufferViews Update(const RenderLightRows& rows, std::uint32_t frameIndex);

private:
	// One kind of light: the rows of this frame, then those of the last one, which temporal reuse evaluates its history with.
	struct LightTable final
	{
		std::span<const std::byte> Lights;
		std::uint32_t Stride = 0;
		std::wstring_view Name;
	};

	void UpdateTable(PersistentStructuredBuffer& buffer, std::vector<std::byte>& previousLights, const LightTable& table);

	struct PreviousLights final
	{
		std::vector<std::byte> Directional;
		std::vector<std::byte> Point;
		std::vector<std::byte> Spot;
		std::vector<std::byte> Rect;
	};

	struct FrameBuffers final
	{
		PersistentStructuredBuffer DirectionalLights;
		PersistentStructuredBuffer PointLights;
		PersistentStructuredBuffer SpotLights;
		PersistentStructuredBuffer RectLights;
	};

	RhiResourceAllocator& m_resources;

	// A frame in flight keeps reading its own tables while the next frame writes another set.
	std::array<FrameBuffers, kRhiMaxFrameSlotCount> m_frames;
	PreviousLights m_previousLights;
	std::vector<std::byte> m_uploadRows;
};
