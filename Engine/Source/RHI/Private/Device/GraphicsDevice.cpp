// What every backend's device shares: its queues, its ray-tracing limits and the interposer that may wrap its presentation.

#include "Device/GraphicsDevice.h"

GraphicsDevice::GraphicsDevice(const RhiInterposerHooks& interposerHooks) noexcept :
	m_interposerHooks(interposerHooks)
{
}

GraphicsDevice::~GraphicsDevice() noexcept = default;

CommandQueues GraphicsDevice::GetCommandQueues() const noexcept
{
	return {m_queues[0].get(), m_queues[1].get(), m_queues[2].get()};
}

void GraphicsDevice::StartInterposer(NativeGraphicsDeviceHandle nativeDevice, const RhiAdapterIdentity& adapter) noexcept
{
	const RhiDeviceCreatedCallback deviceCreated = m_interposerHooks.DeviceCreated;
	m_bInterposerActive = deviceCreated != nullptr && deviceCreated(nativeDevice, adapter, m_interposerHooks.UserData);
}

void GraphicsDevice::NotifyInterposerPresentationReady(bool bReady) noexcept
{
	if (m_interposerHooks.PresentationReady != nullptr)
	{
		m_interposerHooks.PresentationReady(bReady && m_bInterposerActive, m_interposerHooks.UserData);
	}
}

void GraphicsDevice::DisableInterposer() noexcept
{
	m_bInterposerActive = false;
	NotifyInterposerPresentationReady(false);
}

void GraphicsDevice::ShutdownInterposer() noexcept
{
	DisableInterposer();
	if (m_interposerHooks.RuntimeShutdown != nullptr)
	{
		m_interposerHooks.RuntimeShutdown(m_interposerHooks.UserData);
	}
	m_interposerHooks = {};
}
