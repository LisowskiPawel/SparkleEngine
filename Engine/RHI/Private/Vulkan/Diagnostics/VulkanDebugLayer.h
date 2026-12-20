#pragma once

#include "Diagnostics/RhiDiagnostics.h"
#include "Vulkan/VulkanIncludes.h"

#include <deque>
#include <mutex>

class VulkanDebugLayer final : public RenderMessageDiagnostics
{
public:
	VulkanDebugLayer() noexcept = default;

	~VulkanDebugLayer() noexcept override;

	VulkanDebugLayer(const VulkanDebugLayer&) = delete;
	VulkanDebugLayer& operator=(const VulkanDebugLayer&) = delete;
	VulkanDebugLayer(VulkanDebugLayer&&) = delete;
	VulkanDebugLayer& operator=(VulkanDebugLayer&&) = delete;

	void Initialize(VkInstance instance) noexcept;
	void Shutdown() noexcept;

	bool SupportsDebugMessages() const noexcept override { return m_messenger != VK_NULL_HANDLE; }
	bool TryPopMessage(RhiDiagnosticMessage& outMessage) noexcept override;
	void ClearMessages() noexcept override;

private:
	static VkBool32 VKAPI_PTR DebugUtilsCallback(
		VkDebugUtilsMessageSeverityFlagBitsEXT severity,
		VkDebugUtilsMessageTypeFlagsEXT messageTypes,
		const VkDebugUtilsMessengerCallbackDataEXT* callbackData,
		void* userData) noexcept;

	static constexpr std::size_t MaximumMessages = 256;
	std::deque<RhiDiagnosticMessage> m_messages;
	std::mutex m_mutex;

	VkInstance m_instance = VK_NULL_HANDLE;

	VkDebugUtilsMessengerEXT m_messenger = VK_NULL_HANDLE;
	PFN_vkDestroyDebugUtilsMessengerEXT m_destroyMessenger = nullptr;
};
