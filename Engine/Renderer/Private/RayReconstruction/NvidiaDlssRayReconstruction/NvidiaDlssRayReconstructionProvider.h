#pragma once

#include "RHI/Public/Interop/RhiInteropService.h"
#include "Streamline/StreamlineDlssFrameState.h"

class StreamlineFrameResources;
struct RhiCapabilities;

class NvidiaDlssRayReconstructionProvider final
{
public:
	bool Initialize(const RhiCapabilities& capabilities, RhiNativeDeviceQueueInterop nativeInterop);
	void SetDenoisingExtent(RenderViewportExtent extent) noexcept;
	void SetupFrame(const ImageProviderFrameInput& frameInput);
	bool Evaluate(const StreamlineFrameResources& resources, RenderViewportExtent outputExtent);
	void Shutdown() noexcept;

private:
	StreamlineDlssFrameState m_frameState;
	bool m_bInitialized = false;
};
