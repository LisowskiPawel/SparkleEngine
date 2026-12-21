#include "../PCH.h"
#include "Providers/RendererImageProviderStack.h"

#include "Providers/ImageProviderFrameInput.h"
#include "Frame/RenderFrameIdentity.h"
#include "View/RenderView.h"
#include "RayReconstruction/RayReconstructionSettings.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "RHI/Public/Device/RenderDeviceServices.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "RHI/Public/Interop/RhiInteropService.h"
#include "Upscaling/UpscalerSettings.h"

#include <format>
#include <limits>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_rendererImageProviderStackLogger, "Renderer.ImageProviders");

RendererImageProviderStack::RendererImageProviderStack(RenderHardwareInterface& renderHardwareInterface, RenderDeviceServices& deviceServices) :
	m_renderHardwareInterface(renderHardwareInterface),
	m_deviceServices(deviceServices)
{
	UpdateSelection();
}

RendererImageProviderStack::~RendererImageProviderStack() noexcept = default;

void RendererImageProviderStack::UpdateSelection()
{
	const auto upscaling = CVarUpscalerProvider.Get();
	if (upscaling != EUpscalerProviderKind::Linear && upscaling != EUpscalerProviderKind::NvidiaDlss)
	{
		throw Diagnostics::Error("Invalid r.Upscaler.Provider. Use 0 (Linear) or 1 (NVIDIA DLSS) in the shared rendering settings.");
	}

	const auto reconstruction = CVarRayReconstructionMode.Get();
	if (reconstruction != EngineRayReconstructionMode::Off && reconstruction != EngineRayReconstructionMode::NvidiaDlssRayReconstruction)
	{
		throw Diagnostics::Error("Invalid r.RayReconstruction.Mode. Use 0 (Off) or 1 (NVIDIA DLSS Ray Reconstruction) in the shared rendering settings.");
	}

	using Mode = StreamlineDlssProvider::Mode;
	ConfigureFeature(m_upscaler, Mode::SuperResolution, upscaling == EUpscalerProviderKind::NvidiaDlss);
	ConfigureFeature(m_rayReconstruction, Mode::RayReconstruction, reconstruction == EngineRayReconstructionMode::NvidiaDlssRayReconstruction);
	m_bResetHistoryPending = true;
}

void RendererImageProviderStack::ConfigureFeature(FeatureSlot& slot, StreamlineDlssProvider::Mode mode, bool bEnabled)
{
	if (bEnabled == static_cast<bool>(slot.Active))
	{
		return;
	}
	if (!bEnabled)
	{
		slot.LastUse = m_deviceServices.CaptureLastSubmittedState();
		slot.Retired = std::move(slot.Active);
		return;
	}
	if (slot.Retired)
	{
		// The native viewport still belongs to this provider until its last submission completes.
		slot.Active = std::move(slot.Retired);
		return;
	}

	auto provider = std::make_unique<StreamlineDlssProvider>(mode);
	const RhiNativeInteropRequest request{.Consumer = ERhiNativeInteropConsumer::ExternalProvider, .Reason = "Renderer image provider initialization"};
	auto& interop = m_renderHardwareInterface.GetInteropService();
	const auto nativeInterop = interop.GetDeviceQueueInterop(request);
	if (!provider->Initialize(m_renderHardwareInterface.GetCapabilities(), nativeInterop))
	{
		const auto feature = mode == StreamlineDlssProvider::Mode::SuperResolution ? "upscaler" : "ray-reconstruction provider";
		Diagnostics::Fatal(g_rendererImageProviderStackLogger, __FILE__, __LINE__,
		                   std::format("The selected renderer {} failed initialization on the selected backend and adapter. "
		                               "Selection is unchanged. Choose a supported provider or repair its prerequisites.", feature));
	}
	slot.Active = std::move(provider);
}

void RendererImageProviderStack::Refresh() noexcept
{
	if (m_generation == (std::numeric_limits<std::uint64_t>::max)())
	{
		Diagnostics::Fatal(g_rendererImageProviderStackLogger, __FILE__, __LINE__, "Renderer image-provider generation exhausted.");
	}
	UpdateSelection();
	++m_generation;
}

void RendererImageProviderStack::PollRetiredGenerations() noexcept
{
	for (auto* slot : {&m_upscaler, &m_rayReconstruction})
	{
		if (slot->Retired && m_deviceServices.IsSubmissionStateComplete(slot->LastUse))
		{
			slot->Retired.reset();
		}
	}
}

void RendererImageProviderStack::ResetHistory() noexcept
{
	m_bResetHistoryPending = true;
}

static ImageProviderFrameInput BuildImageProviderFrameInput(const RenderView& view, const RenderFrameIdentity& identity, bool bResetHistoryPending) noexcept
{
	return ImageProviderFrameInput{
		.RenderExtent = view.renderExtent,
		.OutputExtent = view.outputExtent,
		.FrameId = identity.FrameId,
		.ProviderGeneration = identity.ImageProviderGeneration,
		.Camera = view.cameraUniform,
		.Temporal = view.temporalUniform,
		.bResetHistory = view.temporalUniform.HistoryValid == 0u || bResetHistoryPending
	};
}

void RendererImageProviderStack::SetupFrame(const RenderView& view, const RenderFrameIdentity& identity)
{
	ImageProviderFrameInput providerInput = BuildImageProviderFrameInput(view, identity, m_bResetHistoryPending);

	m_bResetHistoryPending = false;

	if (m_upscaler.Active)
	{
		m_upscaler.Active->SetupFrame(providerInput);
	}

	if (ShouldUseRayReconstruction(view.viewMode))
	{
		providerInput.OutputExtent = providerInput.RenderExtent;
		m_rayReconstruction.Active->ResolveRenderExtent(providerInput.RenderExtent);
		m_rayReconstruction.Active->SetupFrame(providerInput);
	}
}

RenderViewportExtent RendererImageProviderStack::ResolveRenderExtent(RenderViewportExtent outputExtent) noexcept
{
	if (m_upscaler.Active)
	{
		return m_upscaler.Active->ResolveRenderExtent(outputExtent);
	}
	return outputExtent;
}

ImageProviderGraphKey RendererImageProviderStack::GetFrameGraphKey() const noexcept
{
	return ImageProviderGraphKey{.UpscalerProvider = GetUpscalerProviderSelectionKey(), .RayReconstructionMode = static_cast<std::uint32_t>(CVarRayReconstructionMode.Get())};
}
