#include "RHI/Public/Interop/RhiInteropService.h"

#include "RHI/Public/Descriptors/RhiDescriptorService.h"

RhiInteropService::RhiInteropService(
	ERhiBackendApi api,
	NativeGraphicsDeviceHandle device,
	NativeGraphicsQueueHandle graphicsQueue,
	const RhiDescriptorService& descriptors) noexcept :
	m_api(api),
	m_device(device),
	m_graphicsQueue(graphicsQueue),
	m_descriptors(descriptors)
{
}

RhiNativeDeviceQueueInterop RhiInteropService::GetDeviceQueueInterop(RhiNativeInteropRequest request) const noexcept
{
	if (!IsRhiNativeInteropRequestValid(request))
	{
		return {};
	}
	return {.BackendApi = m_api, .Device = m_device, .GraphicsQueue = m_graphicsQueue, .Request = request};
}

NativeTextureViewInfo RhiInteropService::GetNativeTextureViewInfo(
	RhiResourceViewHandle view,
	RhiResourceHandle resource,
	ResourceState state,
	const RhiNativeInteropRequest& request) const noexcept
{
	if (!IsRhiNativeInteropRequestValid(request))
	{
		return {};
	}
	return m_descriptors.ResolveNativeTextureViewInfo(view, resource, state);
}
