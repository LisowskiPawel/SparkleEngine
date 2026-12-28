// Sends what the Vulkan validation layer reports to the engine log.

#pragma once

#include "Vulkan/VulkanIncludes.h"

class VulkanDebugMessenger final
{
public:
	VulkanDebugMessenger() noexcept = default;

	~VulkanDebugMessenger() noexcept;

	VulkanDebugMessenger(const VulkanDebugMessenger&) = delete;
	VulkanDebugMessenger& operator=(const VulkanDebugMessenger&) = delete;
	VulkanDebugMessenger(VulkanDebugMessenger&&) = delete;
	VulkanDebugMessenger& operator=(VulkanDebugMessenger&&) = delete;

	void Initialize(VkInstance instance) noexcept;
	void Shutdown() noexcept;

private:
	static VkBool32 VKAPI_PTR DebugUtilsCallback(
		VkDebugUtilsMessageSeverityFlagBitsEXT severity,
		VkDebugUtilsMessageTypeFlagsEXT messageTypes,
		const VkDebugUtilsMessengerCallbackDataEXT* callbackData,
		void* userData) noexcept;

	VkInstance m_instance = VK_NULL_HANDLE;

	VkDebugUtilsMessengerEXT m_messenger = VK_NULL_HANDLE;
	PFN_vkDestroyDebugUtilsMessengerEXT m_destroyMessenger = nullptr;
};
