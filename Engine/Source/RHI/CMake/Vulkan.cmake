# Adds the Vulkan backend to the RHI module.

sparkle_add_rhi_implementation(SparkleRHI_Vulkan STATIC Private/Vulkan/VulkanPCH.h ${Vulkan_sources})
target_link_libraries(SparkleRHI_Vulkan PRIVATE SparkleCore imgui imgui_vulkan SparklePlatform
        SparkleRHIDiagnostics Vulkan::Vulkan SparkleVMA)
