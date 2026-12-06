#include "../../PCH.h"
#include "RayReconstruction/NvidiaDlssRayReconstruction/NvidiaDlssRayReconstructionProvider.h"

#include "RayReconstruction/NvidiaDlssRayReconstruction/StreamlineRayReconstructionEvaluation.h"

#include "Streamline/StreamlineFeatureSupport.h"

#include <sl.h>
#include <sl_dlss.h>
#include <sl_dlss_d.h>

class NvidiaDlssRayReconstructionProviderConstants final
{
public:
	static constexpr std::uint32_t kRayReconstructionViewportId = 2u;
};

bool NvidiaDlssRayReconstructionProvider::Initialize(const RhiCapabilities& capabilities, RhiNativeDeviceQueueInterop nativeInterop)
{
	m_bInitialized = IsStreamlineFeatureSupported(sl::kFeatureDLSS_RR, capabilities, nativeInterop);
	return m_bInitialized;
}

void NvidiaDlssRayReconstructionProvider::SetDenoisingExtent(RenderViewportExtent extent) noexcept
{
	m_frameState.StoreResolution(extent, extent);
}

void NvidiaDlssRayReconstructionProvider::SetupFrame(const ImageProviderFrameInput& frameInput)
{
	m_frameState.SetupFrame(frameInput);
}

bool NvidiaDlssRayReconstructionProvider::Evaluate(const RayReconstructionEvaluationDesc& evaluation)
{
	if (!m_bInitialized || !m_frameState.IsValid())
	{
		return false;
	}

	return EvaluateStreamlineRayReconstructionFrame(
	    m_frameState.GetFrameInput(),
	    EUpscalerQualityMode::NativeAA,
	    sl::ViewportHandle{NvidiaDlssRayReconstructionProviderConstants::kRayReconstructionViewportId},
	    evaluation);
}

void NvidiaDlssRayReconstructionProvider::Shutdown() noexcept
{
	if (m_bInitialized)
	{
		(void) slFreeResources(sl::kFeatureDLSS_RR, sl::ViewportHandle{NvidiaDlssRayReconstructionProviderConstants::kRayReconstructionViewportId});
	}
	m_bInitialized = false;
	m_frameState.Reset();
}
