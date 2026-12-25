// One DLSS feature as the renderer uses it: whether it is available, what resolution it wants and its evaluation each frame.

#pragma once

#include "Providers/ImageProviderFrameInput.h"
#include "Providers/UpscalerSettings.h"

#include <cstdint>

struct RhiCapabilities;
struct RhiNativeDeviceQueueInterop;
class StreamlineFrameResources;

class StreamlineDlssProvider final
{
public:
	enum class Mode : std::uint8_t
	{
		SuperResolution,
		RayReconstruction
	};

	explicit StreamlineDlssProvider(Mode mode) noexcept;
	~StreamlineDlssProvider() noexcept;

	StreamlineDlssProvider(const StreamlineDlssProvider&) = delete;
	StreamlineDlssProvider& operator=(const StreamlineDlssProvider&) = delete;

	bool Initialize(const RhiCapabilities& capabilities, RhiNativeDeviceQueueInterop nativeInterop);
	RenderViewportExtent ResolveRenderExtent(RenderViewportExtent outputExtent) noexcept;
	void SetExtents(RenderViewportExtent renderExtent, RenderViewportExtent outputExtent) noexcept;
	void SetupFrame(const ImageProviderFrameInput& frameInput) noexcept;
	bool Evaluate(const StreamlineFrameResources& resources, RenderViewportExtent outputExtent);

private:
	Mode m_mode;
	ImageProviderFrameInput m_frameInput{};
	RenderViewportExtent m_outputExtent{};
	RenderViewportExtent m_renderExtent{};
	UpscalerQualityMode m_qualityMode;
	bool m_bInitialized = false;
	bool m_bFrameValid = false;
};
