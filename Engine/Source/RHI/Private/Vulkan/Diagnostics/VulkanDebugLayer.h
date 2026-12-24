#pragma once

#include "Vulkan/VulkanIncludes.h"

class VulkanDebugLayer final
{
public:
	VulkanDebugLayer() noexcept = default;

	~VulkanDebugLayer() noexcept;

	VulkanDebugLayer(const VulkanDebugLayer&) = delete;
	VulkanDebugLayer& operator=(const VulkanDebugLayer&) = delete;
	VulkanDebugLayer(VulkanDebugLayer&&) = delete;
	VulkanDebugLayer& operator=(VulkanDebugLayer&&) = delete;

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
