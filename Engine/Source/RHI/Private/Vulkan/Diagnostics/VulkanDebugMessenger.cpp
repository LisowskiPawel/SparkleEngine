// Sends what the Vulkan validation layer reports to the engine log.

#include "Vulkan/Diagnostics/VulkanDebugMessenger.h"

#include "Vulkan/Diagnostics/VulkanResult.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanDebugLayerLogger, "RHI.Vulkan.DebugLayer");

VulkanDebugMessenger::~VulkanDebugMessenger() noexcept
{
	Shutdown();
}

void VulkanDebugMessenger::Initialize(VkInstance instance) noexcept
{
	m_instance = instance;
	auto createMessenger = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(m_instance, "vkCreateDebugUtilsMessengerEXT"));
	m_destroyMessenger = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(m_instance, "vkDestroyDebugUtilsMessengerEXT"));
	const bool bMissingFunctions = createMessenger == nullptr || m_destroyMessenger == nullptr;
	if (bMissingFunctions)
	{
		return;
	}

#if ENGINE_GPU_VALIDATION
	const VkDebugUtilsMessengerCreateInfoEXT createInfo{
		.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
		.pNext = nullptr,
		.flags = 0,
		.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
		.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
		.pfnUserCallback = &DebugUtilsCallback,
		.pUserData = nullptr};

	const VkResult result = createMessenger(m_instance, &createInfo, nullptr, &m_messenger);
	const bool bVulkanResultSucceeded = VulkanResult::Succeeded(result);
	if (!bVulkanResultSucceeded)
	{
		const auto resultName = VulkanResult::ToString(result);
		SPDLOG_LOGGER_WARN(g_vulkanDebugLayerLogger, "vkCreateDebugUtilsMessengerEXT failed: {}", resultName);
		return;
	}

	SPDLOG_LOGGER_INFO(g_vulkanDebugLayerLogger, "Vulkan validation is active; its warnings and errors go to this log.");
#endif
}

void VulkanDebugMessenger::Shutdown() noexcept
{
	const bool bHasMessenger = m_instance != VK_NULL_HANDLE && m_messenger != VK_NULL_HANDLE;
	const bool bDestroyMessenger = bHasMessenger && m_destroyMessenger != nullptr;
	if (bDestroyMessenger)
	{
		m_destroyMessenger(m_instance, m_messenger, nullptr);
	}

	m_messenger = VK_NULL_HANDLE;
	m_destroyMessenger = nullptr;
	m_instance = VK_NULL_HANDLE;
}

VkBool32 VKAPI_PTR
VulkanDebugMessenger::DebugUtilsCallback(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* callbackData, void*) noexcept
{
	const bool bMissingMessage = callbackData == nullptr || callbackData->pMessage == nullptr;
	if (bMissingMessage)
	{
		return VK_FALSE;
	}

	const bool bError = (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) != 0;
	if (bError)
	{
		SPDLOG_LOGGER_ERROR(g_vulkanDebugLayerLogger, "{}", callbackData->pMessage);
	}
	else
	{
		SPDLOG_LOGGER_WARN(g_vulkanDebugLayerLogger, "{}", callbackData->pMessage);
	}

	return VK_FALSE;
}
