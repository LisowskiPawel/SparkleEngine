#pragma once

#include "Providers/ImageProviderGraphKey.h"
#include "Viewport/ViewportContracts.h"
#include "RHI/Public/Commands/RhiQueue.h"

#include <cstdint>
#include <memory>
#include <vector>

class NvidiaDlssRayReconstructionProvider;
class RenderDeviceServices;
class RenderHardwareInterface;
class NvidiaDlssUpscalerProvider;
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

	NvidiaDlssUpscalerProvider* GetUpscalerProvider() noexcept { return m_upscaler.get(); }

	NvidiaDlssRayReconstructionProvider* GetRayReconstructionProvider() noexcept { return m_rayReconstruction.get(); }

private:
	void Initialize();
	void InitializeUpscaler();
	void InitializeRayReconstruction();
	void SetupRayReconstructionFrame(ImageProviderFrameInput& input);
	void Shutdown() noexcept;
	static void ShutdownProviders(std::unique_ptr<NvidiaDlssUpscalerProvider>& upscaler, std::unique_ptr<NvidiaDlssRayReconstructionProvider>& rayReconstruction) noexcept;

	struct RetiredGeneration final
	{
		RhiSubmissionState LastUse;
		std::unique_ptr<NvidiaDlssUpscalerProvider> Upscaler;
		std::unique_ptr<NvidiaDlssRayReconstructionProvider> RayReconstruction;
	};

	RenderHardwareInterface& m_renderHardwareInterface;
	RenderDeviceServices& m_deviceServices;
	std::unique_ptr<NvidiaDlssUpscalerProvider> m_upscaler;
	std::unique_ptr<NvidiaDlssRayReconstructionProvider> m_rayReconstruction;
	std::vector<RetiredGeneration> m_retiredGenerations;
	std::uint64_t m_generation = 1;
	bool m_bResetHistoryPending = true;
};
