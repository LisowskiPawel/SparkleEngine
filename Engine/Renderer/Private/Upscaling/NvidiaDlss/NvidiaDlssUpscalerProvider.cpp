#include "Upscaling/NvidiaDlss/NvidiaDlssUpscalerProvider.h"

#include "Upscaling/NvidiaDlss/StreamlineDlssEvaluation.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "Streamline/StreamlineFeatureSupport.h"

#include <sl.h>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_dlssProviderLogger, "Renderer.Streamline.DLSS");

class NvidiaDlssUpscalerProviderConstants final
{
public:
	static constexpr std::uint32_t kDlssViewportId = 1u;
};

bool NvidiaDlssUpscalerProvider::Initialize(const RhiCapabilities& capabilities, RhiNativeDeviceQueueInterop nativeInterop)
{
	m_bInitialized = IsStreamlineFeatureSupported(sl::kFeatureDLSS, capabilities, nativeInterop);
	return m_bInitialized;
}

RenderViewportExtent NvidiaDlssUpscalerProvider::ResolveRenderExtent(RenderViewportExtent outputExtent) noexcept
{
	RenderViewportExtent providerRenderExtent = {};
	if (m_bInitialized)
	{
		providerRenderExtent = QueryStreamlineDlssOptimalRenderExtent(outputExtent, m_frameState.GetRequestedQualityMode());
	}
	return m_frameState.StoreResolution(outputExtent, providerRenderExtent);
}

void NvidiaDlssUpscalerProvider::SetupFrame(const ImageProviderFrameInput& frameInput)
{
	m_frameState.SetupFrame(frameInput);
}

bool NvidiaDlssUpscalerProvider::Evaluate(const StreamlineFrameResources& resources, RenderViewportExtent outputExtent)
{
	if (!m_bInitialized || !m_frameState.IsValid())
	{
		SPDLOG_LOGGER_ERROR(g_dlssProviderLogger, "DLSS frame setup is unavailable or does not match the configured render and output extents.");
		return false;
	}

	return EvaluateStreamlineDlssFrame(m_frameState.GetFrameInput(), m_frameState.GetQualityMode(), sl::ViewportHandle{NvidiaDlssUpscalerProviderConstants::kDlssViewportId}, resources, outputExtent);
}

void NvidiaDlssUpscalerProvider::Shutdown() noexcept
{
	if (m_bInitialized)
	{
		(void) slFreeResources(sl::kFeatureDLSS, sl::ViewportHandle{NvidiaDlssUpscalerProviderConstants::kDlssViewportId});
	}
	m_bInitialized = false;
	m_frameState.Reset();
}
