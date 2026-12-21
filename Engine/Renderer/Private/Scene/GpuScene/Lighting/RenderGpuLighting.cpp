#include "PCH.h"
#include "Scene/GpuScene/Lighting/RenderGpuLighting.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Scene/Preparation/PreparedRenderScene.h"

#include <format>
#include <string>
#include <string_view>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderGpuLightingLogger, "Renderer.RenderGpuLighting");

static void ValidateLightCount(std::string_view lightKind, std::size_t count, std::size_t limit)
{
	if (count > limit)
	{
		const std::string message = std::format("Scene contains {} {} lights, exceeding the renderer limit of {}.", count, lightKind, limit);

		Diagnostics::Fatal(g_renderGpuLightingLogger, __FILE__, __LINE__, message);
	}
}

RenderGpuLighting::RenderGpuLighting(RhiResourceService& resources) noexcept :
    m_resourceService(resources)
{
}

RenderSceneGpuLightingBindings RenderGpuLighting::Update(const PreparedRenderScene& preparedScene, std::uint32_t frameIndex)
{
	FrameStorage& storage = m_frames[frameIndex % m_frames.size()];
	const auto directional = preparedScene.directionalLights.GetShaderRows();
	const auto point = preparedScene.pointLights.GetShaderRows();
	const auto spot = preparedScene.spotLights.GetShaderRows();
	const auto rect = preparedScene.rectLights.GetShaderRows();
	ValidateLightCount("directional", directional.size(), 2u);
	ValidateLightCount("point", point.size(), 1024u);
	ValidateLightCount("spot", spot.size(), 1024u);
	ValidateLightCount("rect", rect.size(), 1024u);
	const SceneLightingUniformData uniform{
		.DirectionalLightCount = static_cast<std::uint32_t>(directional.size()),
		.PointLightCount = static_cast<std::uint32_t>(point.size()),
		.SpotLightCount = static_cast<std::uint32_t>(spot.size()),
		.RectLightCount = static_cast<std::uint32_t>(rect.size())
	};

	storage.DirectionalLights.Update(m_resourceService, directional, L"DirectionalLights");
	storage.PointLights.Update(m_resourceService, point, L"PointLights");
	storage.SpotLights.Update(m_resourceService, spot, L"SpotLights");
	storage.RectLights.Update(m_resourceService, rect, L"RectLights");

	return RenderSceneGpuLightingBindings{
	    .Uniform = uniform,
	    .DirectionalLights = storage.DirectionalLights.GetBinding(),
	    .PointLights = storage.PointLights.GetBinding(),
	    .SpotLights = storage.SpotLights.GetBinding(),
	    .RectLights = storage.RectLights.GetBinding()};
}

void RenderGpuLighting::Reset() noexcept
{
	for (FrameStorage& storage : m_frames)
	{
		storage.DirectionalLights.Reset();
		storage.PointLights.Reset();
		storage.SpotLights.Reset();
		storage.RectLights.Reset();
	}
}
