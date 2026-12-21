#pragma once

#include "Providers/ImageProviderGraphKey.h"
#include "Streamline/StreamlineDlssProvider.h"
#include "Viewport/ViewportContracts.h"
#include "RHI/Public/Commands/RhiQueue.h"

#include <cstdint>
#include <memory>

class RenderDeviceServices;
class RenderHardwareInterface;
struct RenderFrameIdentity;
struct RenderView;
struct ImageProviderFrameInput;

class RendererImageProviderStack final
{
public:
	RendererImageProviderStack(RenderHardwareInterface& renderHardwareInterface, RenderDeviceServices& deviceServices);
	~RendererImageProviderStack() noexcept;

	RendererImageProviderStack(const RendererImageProviderStack&) = delete;
	RendererImageProviderStack& operator=(const RendererImageProviderStack&) = delete;
	RendererImageProviderStack(RendererImageProviderStack&&) = delete;
	RendererImageProviderStack& operator=(RendererImageProviderStack&&) = delete;

	void ResetHistory() noexcept;
	void Refresh() noexcept;
	void PollRetiredGenerations() noexcept;
	void SetupFrame(const RenderView& view, const RenderFrameIdentity& identity);
	RenderViewportExtent ResolveRenderExtent(RenderViewportExtent outputExtent) noexcept;

	ImageProviderGraphKey GetFrameGraphKey() const noexcept;

	std::uint64_t GetGeneration() const noexcept { return m_generation; }

	StreamlineDlssProvider* GetUpscalerProvider() noexcept { return m_upscaler.Active.get(); }

	StreamlineDlssProvider* GetRayReconstructionProvider() noexcept { return m_rayReconstruction.Active.get(); }

private:
	struct FeatureSlot final
	{
		std::unique_ptr<StreamlineDlssProvider> Active;
		std::unique_ptr<StreamlineDlssProvider> Retired;
		RhiSubmissionState LastUse;
	};

	void UpdateSelection();
	void ConfigureFeature(FeatureSlot& slot, StreamlineDlssProvider::Mode mode, bool bEnabled);

	RenderHardwareInterface& m_renderHardwareInterface;
	RenderDeviceServices& m_deviceServices;
	FeatureSlot m_upscaler;
	FeatureSlot m_rayReconstruction;
	std::uint64_t m_generation = 1;
	bool m_bResetHistoryPending = true;
};
