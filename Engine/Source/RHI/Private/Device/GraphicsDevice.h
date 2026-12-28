// What every backend's device shares: its queues, its ray-tracing limits and the interposer that may wrap its presentation.

#pragma once

#include "Commands/CommandQueue.h"
#include "RHI/Public/Interop/RhiInterposerHooks.h"
#include "RHI/Public/RayTracing/RhiAccelerationStructureDesc.h"

#include <array>
#include <memory>

class GraphicsDevice
{
public:
	virtual ~GraphicsDevice() noexcept;

	GraphicsDevice(const GraphicsDevice&) = delete;
	GraphicsDevice& operator=(const GraphicsDevice&) = delete;
	GraphicsDevice(GraphicsDevice&&) = delete;
	GraphicsDevice& operator=(GraphicsDevice&&) = delete;

	CommandQueues GetCommandQueues() const noexcept;

	const RhiRayTracingCapabilities& GetRayTracingCapabilities() const noexcept { return m_rayTracingCapabilities; }

	// Tells the interposer whether the current swap chain goes through it.
	void NotifyInterposerPresentationReady(bool bReady) noexcept;

	// The interposer needs the native device and swap chain while it shuts down.
	void ShutdownInterposer() noexcept;

protected:
	explicit GraphicsDevice(const RhiInterposerHooks& interposerHooks) noexcept;

	void StartInterposer(NativeGraphicsDeviceHandle nativeDevice, const RhiAdapterIdentity& adapter) noexcept;
	void DisableInterposer() noexcept;

	std::array<std::unique_ptr<CommandQueue>, RhiQueueTypeCount> m_queues;
	RhiRayTracingCapabilities m_rayTracingCapabilities;
	RhiInterposerHooks m_interposerHooks;
	bool m_bInterposerActive = false;
};
