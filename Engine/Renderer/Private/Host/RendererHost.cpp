#include "Host/RendererHost.h"

#include "Frame/FramePipeline.h"
#include "Host/RendererBackendOwner.h"
#include "RHI/Public/Device/RhiDeviceLaunch.h"
#include "Pipeline/RenderPassRuntimeCache.h"
#include "RHI/Public/Device/RenderDeviceServices.h"
#include "Window/Window.h"

RendererHost::RendererHost(Window& window, const RhiDeviceLaunch& deviceLaunch) :
	m_window(window)
{
	m_backendOwner = std::make_unique<RendererBackendOwner>(m_window, deviceLaunch);
	RenderDeviceServices& deviceServices = m_backendOwner->GetDeviceServices();
	m_renderPassRuntimeCache = std::make_unique<RenderPassRuntimeCache>(deviceServices);
}

RendererHost::~RendererHost() noexcept = default;

void RendererHost::ReloadShaders()
{
	m_renderPassRuntimeCache->ReloadShaders();
}

std::uint64_t RendererHost::GetShaderGeneration() const noexcept
{
	return m_renderPassRuntimeCache->GetShaderGeneration();
}

void RendererHost::SettleForShutdown() noexcept
{
	m_backendOwner->GetDeviceServices().SettleForShutdown();
}

std::unique_ptr<FramePipeline> RendererHost::CreateFramePipeline(enki::TaskScheduler* io, enki::TaskScheduler* cpu, enki::TaskScheduler* frameScheduler, bool bEnableUiRenderPackets)
{
	RenderDeviceServices& deviceServices = m_backendOwner->GetDeviceServices();
	return std::unique_ptr<FramePipeline>(new FramePipeline(m_window, deviceServices, *m_renderPassRuntimeCache, io, cpu, frameScheduler, bEnableUiRenderPackets));
}
