#pragma once

#include "RHI/Public/Presentation/RhiFrameLatencyMarker.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"

#include <cstdint>
#include <span>

struct RhiAdapterIdentity;

enum class ERhiInterposerInterfaceKind : std::uint8_t
{
	GraphicsDevice = 0,
	GraphicsQueue,
	PresentationFactory,
	PresentationSurface,
	// Vulkan: the vkQueuePresentKHR entry point.
	QueuePresentFunction
};

// Vulkan has no single interface that identifies its instance, adapter and queues, so DeviceCreated receives the
// address of this record through the device handle.
struct RhiVulkanNativeDevice final
{
	void* Instance = nullptr;
	void* PhysicalDevice = nullptr;
	void* Device = nullptr;
	std::uint32_t GraphicsQueueFamily = 0;
	std::uint32_t ComputeQueueFamily = 0;
};

struct RhiVulkanExtensionRequirements final
{
	std::span<const char* const> Instance;
	std::span<const char* const> Device;
};

using RhiDeviceCreatedCallback = bool (*)(NativeGraphicsDeviceHandle nativeDevice, const RhiAdapterIdentity& adapter, void* userData) noexcept;

// The names stay valid until RuntimeShutdown.
using RhiVulkanExtensionRequirementsCallback = RhiVulkanExtensionRequirements (*)(void* userData) noexcept;

// On replacement, UpgradeInterface transfers one native-interface ownership
// reference to the caller. ResolveNativeInterface does the same.
using RhiInterfaceUpgradeCallback = bool (*)(ERhiInterposerInterfaceKind kind, void** nativeInterface, void* userData) noexcept;
using RhiInterfaceResolveCallback = bool (*)(ERhiInterposerInterfaceKind kind, void* externalInterface, void** nativeInterface, void* userData) noexcept;
using RhiPresentationReadyCallback = void (*)(bool bReady, void* userData) noexcept;
using RhiFrameMarkerCallback = void (*)(ERhiFrameLatencyMarker marker, std::uint64_t frameId, void* userData) noexcept;
using RhiRuntimeShutdownCallback = void (*)(void* userData) noexcept;

struct RhiInterposerHooks final
{
	RhiDeviceCreatedCallback DeviceCreated = nullptr;
	RhiInterfaceUpgradeCallback UpgradeInterface = nullptr;
	RhiInterfaceResolveCallback ResolveNativeInterface = nullptr;
	RhiPresentationReadyCallback PresentationReady = nullptr;
	RhiFrameMarkerCallback FrameMarker = nullptr;
	RhiRuntimeShutdownCallback RuntimeShutdown = nullptr;
	RhiVulkanExtensionRequirementsCallback VulkanExtensionRequirements = nullptr;
	void* UserData = nullptr;
};
