// Marks regions of a Vulkan command buffer for GPU debuggers.

#pragma once

#include "RHI/Public/Commands/RhiCommandList.h"
#include "Vulkan/VulkanIncludes.h"

#include <string_view>

struct VulkanDebugEventFunctions final
{
	PFN_vkCmdBeginDebugUtilsLabelEXT BeginLabel = nullptr;
	PFN_vkCmdEndDebugUtilsLabelEXT EndLabel = nullptr;
	PFN_vkCmdInsertDebugUtilsLabelEXT InsertLabel = nullptr;

	bool SupportsScopes() const noexcept
	{
		const bool bScopes = BeginLabel != nullptr && EndLabel != nullptr;
		return bScopes;
	}
};

class VulkanDebugEvents final
{
public:
	static void BeginScope(VkCommandBuffer commandBuffer, const VulkanDebugEventFunctions& functions, std::string_view label, RhiDiagnosticLabelColor color) noexcept;
	static void EndScope(VkCommandBuffer commandBuffer, const VulkanDebugEventFunctions& functions) noexcept;
	static void InsertMarker(VkCommandBuffer commandBuffer, const VulkanDebugEventFunctions& functions, std::string_view label, RhiDiagnosticLabelColor color) noexcept;

	VulkanDebugEvents() = delete;
	~VulkanDebugEvents() = delete;

private:
	static VkDebugUtilsLabelEXT BuildLabel(const char* label, RhiDiagnosticLabelColor color) noexcept;
};
