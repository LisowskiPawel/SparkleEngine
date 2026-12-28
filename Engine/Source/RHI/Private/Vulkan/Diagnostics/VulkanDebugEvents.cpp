// Marks regions of a Vulkan command buffer for GPU debuggers.

#include "Vulkan/Diagnostics/VulkanDebugEvents.h"

#include <string>

void VulkanDebugEvents::BeginScope(VkCommandBuffer commandBuffer, const VulkanDebugEventFunctions& functions, std::string_view label, RhiDiagnosticLabelColor color) noexcept
{
	const bool bSkipLabel = commandBuffer == VK_NULL_HANDLE || !functions.SupportsScopes();
	if (bSkipLabel)
	{
		return;
	}

	const std::string ownedLabel(label);
	auto* const ownedLabelText = ownedLabel.c_str();
	const VkDebugUtilsLabelEXT nativeLabel = BuildLabel(ownedLabelText, color);
	functions.BeginLabel(commandBuffer, &nativeLabel);
}

void VulkanDebugEvents::EndScope(VkCommandBuffer commandBuffer, const VulkanDebugEventFunctions& functions) noexcept
{
	const bool bCanEndLabel = commandBuffer != VK_NULL_HANDLE && functions.SupportsScopes();
	if (bCanEndLabel)
	{
		functions.EndLabel(commandBuffer);
	}
}

void VulkanDebugEvents::InsertMarker(VkCommandBuffer commandBuffer, const VulkanDebugEventFunctions& functions, std::string_view label, RhiDiagnosticLabelColor color) noexcept
{
	const bool bSkipMarker = commandBuffer == VK_NULL_HANDLE || functions.InsertLabel == nullptr;
	if (bSkipMarker)
	{
		return;
	}

	const std::string ownedLabel(label);
	auto* const ownedLabelText = ownedLabel.c_str();
	const VkDebugUtilsLabelEXT nativeLabel = BuildLabel(ownedLabelText, color);
	functions.InsertLabel(commandBuffer, &nativeLabel);
}

VkDebugUtilsLabelEXT VulkanDebugEvents::BuildLabel(const char* label, RhiDiagnosticLabelColor color) noexcept
{
	auto resolvedLabel = VkDebugUtilsLabelEXT{
		.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT,
		.pNext = nullptr,
		.pLabelName = label,
		.color = {static_cast<float>(color.Red) / 255.0f, static_cast<float>(color.Green) / 255.0f, static_cast<float>(color.Blue) / 255.0f, static_cast<float>(color.Alpha) / 255.0f}};
	return resolvedLabel;
}
