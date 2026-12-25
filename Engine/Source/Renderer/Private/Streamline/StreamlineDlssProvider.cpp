// One DLSS feature as the renderer uses it: whether it is available, what resolution it wants and its evaluation each frame.

#include "Streamline/StreamlineDlssProvider.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"
#include "Streamline/StreamlineDlssOptions.h"
#include "Streamline/StreamlineFeatureSupport.h"
#include "Streamline/StreamlineFrameEvaluation.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_streamlineDlssEvaluationLogger, "Renderer.Streamline.DLSS");

static sl::Feature GetFeature(StreamlineDlssProvider::Mode mode) noexcept
{
	return mode == StreamlineDlssProvider::Mode::SuperResolution ? sl::kFeatureDLSS : sl::kFeatureDLSS_RR;
}

static sl::ViewportHandle GetViewport(StreamlineDlssProvider::Mode mode) noexcept
{
	return sl::ViewportHandle{mode == StreamlineDlssProvider::Mode::SuperResolution ? 1u : 2u};
}

static RenderViewportExtent ResolveDlssRenderExtent(RenderViewportExtent outputExtent, UpscalerQualityMode qualityMode) noexcept
{
	sl::DLSSOptimalSettings settings{};
	const sl::DLSSOptions options = BuildStreamlineDlssOptions(qualityMode, outputExtent);
	if (slDLSSGetOptimalSettings(options, settings) != sl::Result::eOk)
	{
		Diagnostics::Fatal(g_streamlineDlssEvaluationLogger, __FILE__, __LINE__, "Streamline DLSS could not resolve its render extent.");
	}
	return RenderViewportExtent{settings.optimalRenderWidth, settings.optimalRenderHeight};
}

StreamlineDlssProvider::StreamlineDlssProvider(Mode mode) noexcept :
	m_mode(mode),
	m_qualityMode(CVarUpscalerQualityMode.Get())
{
}

StreamlineDlssProvider::~StreamlineDlssProvider() noexcept
{
	const bool bFreed = !m_bInitialized || slFreeResources(GetFeature(m_mode), GetViewport(m_mode)) == sl::Result::eOk;
	if (!bFreed)
	{
		SPDLOG_LOGGER_WARN(g_streamlineDlssEvaluationLogger, "Streamline did not release the DLSS viewport resources.");
	}
}

bool StreamlineDlssProvider::Initialize(const RhiCapabilities& capabilities, RhiNativeDeviceQueueInterop nativeInterop)
{
	m_bInitialized = IsStreamlineFeatureSupported(GetFeature(m_mode), capabilities, nativeInterop);
	return m_bInitialized;
}

RenderViewportExtent StreamlineDlssProvider::ResolveRenderExtent(RenderViewportExtent outputExtent) noexcept
{
	const RenderViewportExtent renderExtent = m_bInitialized ? ResolveDlssRenderExtent(outputExtent, CVarUpscalerQualityMode.Get()) : RenderViewportExtent{};
	SetExtents(renderExtent, outputExtent);
	return m_renderExtent;
}

void StreamlineDlssProvider::SetExtents(RenderViewportExtent renderExtent, RenderViewportExtent outputExtent) noexcept
{
	m_renderExtent = renderExtent;
	m_outputExtent = outputExtent;
	m_bFrameValid = false;
}

void StreamlineDlssProvider::SetupFrame(const ImageProviderFrameInput& input) noexcept
{
	m_frameInput = input;
	const UpscalerQualityMode qualityMode = CVarUpscalerQualityMode.Get();
	if (qualityMode != m_qualityMode)
	{
		m_qualityMode = qualityMode;
		m_frameInput.bResetHistory = true;
	}

	const bool bOutputReady = m_renderExtent.IsValid() && input.OutputExtent == m_outputExtent;
	m_bFrameValid = bOutputReady && input.RenderExtent == m_renderExtent;
}

bool StreamlineDlssProvider::Evaluate(const StreamlineFrameResources& resources, RenderViewportExtent outputExtent)
{
	if (!m_bInitialized || !m_bFrameValid)
	{
		if (m_mode == Mode::SuperResolution)
		{
			SPDLOG_LOGGER_ERROR(g_streamlineDlssEvaluationLogger, "DLSS frame setup is unavailable or does not match the configured render and output extents.");
		}
		return false;
	}

	const bool bReconstruct = m_mode == Mode::RayReconstruction;
	// Ray Reconstruction upscales in the configured quality mode; without an upscaling extent it resolves natively.
	const bool bNativeReconstruction = bReconstruct && m_renderExtent == m_outputExtent;
	const UpscalerQualityMode quality = bNativeReconstruction ? UpscalerQualityMode::NativeAA : m_qualityMode;
	const sl::ViewportHandle viewport = GetViewport(m_mode);
	StreamlineFrameEvaluation evaluation(viewport, resources);
	const bool bHasToken = evaluation.AcquireFrameToken(m_frameInput.FrameId);
	if (!bHasToken || !ConfigureStreamlineDlss(viewport, quality, outputExtent))
	{
		return false;
	}
	if (bReconstruct && !ConfigureStreamlineRayReconstruction(viewport, quality, outputExtent, m_frameInput.Camera))
	{
		return false;
	}
	return evaluation.Evaluate(GetFeature(m_mode), m_frameInput);
}
