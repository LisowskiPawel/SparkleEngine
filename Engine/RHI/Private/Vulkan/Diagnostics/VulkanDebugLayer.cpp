#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Diagnostics/VulkanDebugLayer.h"

#include "Vulkan/Core/VulkanResult.h"

#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanDebugLayerLogger, "RHI.Vulkan.DebugLayer");

VulkanDebugLayer::~VulkanDebugLayer() noexcept
{
	Shutdown();
}

void VulkanDebugLayer::Initialize(VkInstance instance) noexcept
{
	Shutdown();
	m_instance = instance;
	if (m_instance == VK_NULL_HANDLE)
	{
		return;
	}

	auto createMessenger = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(m_instance, "vkCreateDebugUtilsMessengerEXT"));
	m_destroyMessenger = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(m_instance, "vkDestroyDebugUtilsMessengerEXT"));
	if (createMessenger == nullptr || m_destroyMessenger == nullptr)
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
		.pUserData = this
	};

	const VkResult result = createMessenger(m_instance, &createInfo, nullptr, &m_messenger);
	if (!VulkanResult::Succeeded(result))
	{
		SPDLOG_LOGGER_WARN(g_vulkanDebugLayerLogger, "vkCreateDebugUtilsMessengerEXT failed: {}", VulkanResult::ToString(result));
	}
	#endif
}

void VulkanDebugLayer::Shutdown() noexcept
{
	if (m_instance != VK_NULL_HANDLE && m_messenger != VK_NULL_HANDLE && m_destroyMessenger != nullptr)
	{
		m_destroyMessenger(m_instance, m_messenger, nullptr);
	}
	m_messenger = VK_NULL_HANDLE;
	m_destroyMessenger = nullptr;
	m_instance = VK_NULL_HANDLE;
}

bool VulkanDebugLayer::TryPopMessage(RhiDiagnosticMessage& outMessage) noexcept
{
	std::lock_guard lock(m_mutex);
	if (m_messages.empty())
	{
		return false;
	}

	outMessage = std::move(m_messages.front());
	m_messages.pop_front();
	return true;
}

void VulkanDebugLayer::ClearMessages() noexcept
{
	std::lock_guard lock(m_mutex);
	m_messages.clear();
}

VkBool32 VKAPI_PTR VulkanDebugLayer::DebugUtilsCallback(
	VkDebugUtilsMessageSeverityFlagBitsEXT severity,
	VkDebugUtilsMessageTypeFlagsEXT messageTypes,
	const VkDebugUtilsMessengerCallbackDataEXT* callbackData,
	void* userData) noexcept
{
	auto* layer = static_cast<VulkanDebugLayer*>(userData);
	if (layer == nullptr || callbackData == nullptr)
	{
		return VK_FALSE;
	}

	ERhiDiagnosticMessageSeverity sparkleSeverity = ERhiDiagnosticMessageSeverity::Info;
	if ((severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) != 0)
	{
		sparkleSeverity = ERhiDiagnosticMessageSeverity::Error;
	}
	else if ((severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) != 0)
	{
		sparkleSeverity = ERhiDiagnosticMessageSeverity::Warning;
	}
	else if ((severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT) != 0)
	{
		sparkleSeverity = ERhiDiagnosticMessageSeverity::Verbose;
	}

	ERhiDiagnosticMessageCategory sparkleCategory = ERhiDiagnosticMessageCategory::General;
	if ((messageTypes & VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT) != 0)
	{
		sparkleCategory = ERhiDiagnosticMessageCategory::Validation;
	}
	else if ((messageTypes & VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT) != 0)
	{
		sparkleCategory = ERhiDiagnosticMessageCategory::Performance;
	}

	const char* const message = callbackData->pMessage != nullptr ? callbackData->pMessage : "";
	std::lock_guard lock(layer->m_mutex);
	if (layer->m_messages.size() >= MaximumMessages)
	{
		layer->m_messages.pop_front();
	}
	layer->m_messages.push_back({.Severity = sparkleSeverity, .Category = sparkleCategory, .Text = message});
	return VK_FALSE;
}
