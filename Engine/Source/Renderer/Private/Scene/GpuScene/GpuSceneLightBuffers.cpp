// The scene's lights as the per-frame GPU tables the lighting shaders read.

#include "Scene/GpuScene/GpuSceneLightBuffers.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Scene/Frame/RenderSceneFrame.h"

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

GpuSceneLightBuffers::GpuSceneLightBuffers(RhiResourceService& resources) noexcept :
	m_resources(resources)
{
}

void GpuSceneLightBuffers::UpdateTable(PersistentStructuredBuffer& buffer, std::vector<std::byte>& previousLights, const LightTable& table)
{
	// Lights that came or went drop the reservoir history, so their old rows are never read.
	const bool bPreviousLightsSizeDiffers = previousLights.size() != table.Lights.size();
	if (bPreviousLightsSizeDiffers)
	{
		previousLights.assign(table.Lights.begin(), table.Lights.end());
	}

	std::vector<std::byte> rows(table.Lights.begin(), table.Lights.end());
	rows.insert(rows.end(), previousLights.begin(), previousLights.end());
	buffer.Update(m_resources, rows, table.Stride, table.Name);
	previousLights.assign(table.Lights.begin(), table.Lights.end());
}

GpuSceneLightBufferViews GpuSceneLightBuffers::Update(const RenderSceneFrame& frame, std::uint32_t frameIndex)
{
	const auto directionalLightCount = frame.DirectionalLights.size();
	const auto pointLightCount = frame.PointLights.size();
	const auto spotLightCount = frame.SpotLights.size();
	const auto rectLightCount = frame.RectLights.size();
	const SceneLightingUniformData uniform{
		.DirectionalLightCount = ValidateLightCount("directional", directionalLightCount, kMaximumDirectionalLightCount),
		.PointLightCount = ValidateLightCount("point", pointLightCount, kMaximumLocalLightCountPerKind),
		.SpotLightCount = ValidateLightCount("spot", spotLightCount, kMaximumLocalLightCountPerKind),
		.RectLightCount = ValidateLightCount("rect", rectLightCount, kMaximumLocalLightCountPerKind)};

	FrameBuffers& buffers = m_frames[frameIndex % m_frames.size()];
	UpdateTable(
		buffers.DirectionalLights,
		m_previousLights.Directional,
		{.Lights = std::as_bytes(std::span(frame.DirectionalLights)), .Stride = sizeof(DirectionalLightGpuData), .Name = L"DirectionalLights"});
	UpdateTable(buffers.PointLights, m_previousLights.Point, {.Lights = std::as_bytes(std::span(frame.PointLights)), .Stride = sizeof(PointLightGpuData), .Name = L"PointLights"});
	UpdateTable(buffers.SpotLights, m_previousLights.Spot, {.Lights = std::as_bytes(std::span(frame.SpotLights)), .Stride = sizeof(SpotLightGpuData), .Name = L"SpotLights"});
	UpdateTable(buffers.RectLights, m_previousLights.Rect, {.Lights = std::as_bytes(std::span(frame.RectLights)), .Stride = sizeof(RectLightGpuData), .Name = L"RectLights"});

	GpuSceneLightBufferViews update = {
		.Uniform = uniform,
		.DirectionalLights = buffers.DirectionalLights.GetView(),
		.PointLights = buffers.PointLights.GetView(),
		.SpotLights = buffers.SpotLights.GetView(),
		.RectLights = buffers.RectLights.GetView()};
	return update;
}
