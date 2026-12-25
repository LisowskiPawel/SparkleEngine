// Owns the process-wide graphics integrations that must be running before the device is created and stay alive after it is gone.

#pragma once

#include "Core/Public/Threading/ThreadOwnership.h"
#include "RHI/Public/Device/RhiDeviceDesc.h"
#include "Renderer/Public/RendererGraphicsLaunch.h"
#include <memory>

#include <cstdint>

class RhiGpuCrash;

class RendererExternalRuntime final
{
public:
	explicit RendererExternalRuntime(const RendererGraphicsLaunch& graphicsLaunch);
	~RendererExternalRuntime() noexcept;

	RendererExternalRuntime(const RendererExternalRuntime&) = delete;
	RendererExternalRuntime& operator=(const RendererExternalRuntime&) = delete;

	const RhiDeviceDesc& GetDeviceDesc() const noexcept;
	void BeginSimulationFrame(std::uint64_t frameId) noexcept;
	void EndSimulationFrame(std::uint64_t frameId) noexcept;

private:
	Threading::OwnerThread m_owner{"Renderer external runtime"};

	RhiDeviceDesc m_deviceLaunch;
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	std::unique_ptr<RhiGpuCrash> m_gpuCrash;
	#endif
	#if SPARKLE_WITH_EXTERNAL_CAPTURE
	std::unique_ptr<RhiExternalCapture> m_externalCapture;
	#endif
};
