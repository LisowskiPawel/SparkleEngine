#pragma once

#include "RHI/Public/Core/RhiBackendApi.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"
#include "RHI/Public/Resources/RhiResourceView.h"
#include "RHI/Public/RHIAPI.h"
#include "RHI/Public/Interop/ResourceState.h"

#include <cstdint>

enum class ERhiNativeInteropConsumer : std::uint8_t
{
	Unknown = 0,
	Diagnostics,
	ExternalProvider,
	Presentation
};

struct RhiNativeInteropRequest final
{
	ERhiNativeInteropConsumer Consumer = ERhiNativeInteropConsumer::Unknown;
	const char* Reason = "";
};

constexpr bool IsRhiNativeInteropRequestValid(const RhiNativeInteropRequest& request) noexcept
{
	return request.Consumer != ERhiNativeInteropConsumer::Unknown && request.Reason != nullptr && request.Reason[0] != '\0';
}

struct RhiNativeDeviceQueueInterop final
{
	ERhiBackendApi BackendApi = ERhiBackendApi::Unknown;
	NativeGraphicsDeviceHandle Device = {};
	NativeGraphicsQueueHandle GraphicsQueue = {};
	RhiNativeInteropRequest Request = {};

	constexpr explicit operator bool() const noexcept { return Device.Value != nullptr && GraphicsQueue.Value != nullptr; }
};

class RhiDescriptorService;

class SPARKLE_RHI_API RhiInteropService final
{
public:
	RhiInteropService(ERhiBackendApi api, NativeGraphicsDeviceHandle device, NativeGraphicsQueueHandle graphicsQueue, const RhiDescriptorService& descriptors) noexcept;
	RhiInteropService(const RhiInteropService&) = delete;
	RhiInteropService& operator=(const RhiInteropService&) = delete;
	RhiInteropService(RhiInteropService&&) = delete;
	RhiInteropService& operator=(RhiInteropService&&) = delete;

	RhiNativeDeviceQueueInterop GetDeviceQueueInterop(RhiNativeInteropRequest request) const noexcept;
	NativeTextureViewInfo GetNativeTextureViewInfo(RhiResourceViewHandle view, RhiResourceHandle resource, ResourceState state, const RhiNativeInteropRequest& request) const noexcept;

private:
	ERhiBackendApi m_api;
	NativeGraphicsDeviceHandle m_device;
	NativeGraphicsQueueHandle m_graphicsQueue;
	const RhiDescriptorService& m_descriptors;
};
