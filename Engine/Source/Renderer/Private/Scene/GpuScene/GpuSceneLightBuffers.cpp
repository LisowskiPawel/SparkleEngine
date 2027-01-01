// The scene's lights as the per-frame GPU tables the lighting shaders read.

#include "Scene/GpuScene/GpuSceneLightBuffers.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Scene/Frame/RenderSceneFrameLights.h"

#include <format>
#include <string>
#include <string_view>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_gpuSceneLightBuffersLogger, "Renderer.GpuSceneLightBuffers");

static constexpr std::size_t kMaximumDirectionalLightCount = 2u;
static constexpr std::size_t kMaximumLocalLightCountPerKind = 1024u;

static std::uint32_t ValidateLightCount(std::string_view lightKind, std::size_t count, std::size_t limit)
{
	const bool bCountAboveLimit = count > limit;
	if (bCountAboveLimit)
	{
		const std::string message = std::format("Scene contains {} {} lights, exceeding the renderer limit of {}.", count, lightKind, limit);
		Diagnostics::Fatal(g_gpuSceneLightBuffersLogger, __FILE__, __LINE__, message);
	}

	const std::uint32_t lightCount = static_cast<std::uint32_t>(count);
	return lightCount;
}

GpuSceneLightBuffers::GpuSceneLightBuffers(RhiResourceAllocator& resources) noexcept :
	m_resources(resources)
{
}

void GpuSceneLightBuffers::UpdateTable(PersistentStructuredBuffer& buffer, std::vector<std::byte>& previousLights, const LightTable& table)
{
	// Lights that came or went drop the reservoir history, so their old rows are never read.
	const bool bSameCount = previousLights.size() == table.Lights.size();
	const std::span<const std::byte> previous = bSameCount ? std::span<const std::byte>(previousLights) : table.Lights;
	m_uploadRows.assign(table.Lights.begin(), table.Lights.end());
	m_uploadRows.insert(m_uploadRows.end(), previous.begin(), previous.end());
	buffer.Update(m_resources, m_uploadRows, table.Stride, table.Name);
	previousLights.assign(table.Lights.begin(), table.Lights.end());
}

GpuSceneLightBufferViews GpuSceneLightBuffers::Update(const RenderLightRows& rows, std::uint32_t frameIndex)
{
	const SceneLightingUniformData uniform{
		.DirectionalLightCount = ValidateLightCount("directional", rows.Directional.size(), kMaximumDirectionalLightCount),
		.PointLightCount = ValidateLightCount("point", rows.Point.size(), kMaximumLocalLightCountPerKind),
		.SpotLightCount = ValidateLightCount("spot", rows.Spot.size(), kMaximumLocalLightCountPerKind),
		.RectLightCount = ValidateLightCount("rect", rows.Rect.size(), kMaximumLocalLightCountPerKind)};

	FrameBuffers& buffers = m_frames[frameIndex % m_frames.size()];
	UpdateTable(
		buffers.DirectionalLights,
		m_previousLights.Directional,
		{.Lights = std::as_bytes(std::span(rows.Directional)), .Stride = sizeof(DirectionalLightGpuData), .Name = L"DirectionalLights"});
	UpdateTable(buffers.PointLights, m_previousLights.Point, {.Lights = std::as_bytes(std::span(rows.Point)), .Stride = sizeof(PointLightGpuData), .Name = L"PointLights"});
	UpdateTable(buffers.SpotLights, m_previousLights.Spot, {.Lights = std::as_bytes(std::span(rows.Spot)), .Stride = sizeof(SpotLightGpuData), .Name = L"SpotLights"});
	UpdateTable(buffers.RectLights, m_previousLights.Rect, {.Lights = std::as_bytes(std::span(rows.Rect)), .Stride = sizeof(RectLightGpuData), .Name = L"RectLights"});

	GpuSceneLightBufferViews update = {
		.Uniform = uniform,
		.DirectionalLights = buffers.DirectionalLights.GetView(),
		.PointLights = buffers.PointLights.GetView(),
		.SpotLights = buffers.SpotLights.GetView(),
		.RectLights = buffers.RectLights.GetView()};
	return update;
}
