sparkle_declare_git_dependency(sparkle_vma https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git
        009ecd192c1289c7529bff248a16cfe896254816 REQUIRED_PATHS include/vk_mem_alloc.h LICENSE.txt)
if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    return()
endif()
sparkle_prepare_patched_dependency_files("${sparkle_vma_SOURCE_DIR}" "${sparkle_vma_BINARY_DIR}"
        "${CMAKE_CURRENT_LIST_DIR}/Patches/VmaCopyMappingLifetime.patch" patched_source include/vk_mem_alloc.h)
sparkle_add_vendor_library(SparkleVMA "${patched_source}/include" "${CMAKE_CURRENT_LIST_DIR}/Bindings/VmaImplementation.cpp")
target_compile_features(SparkleVMA PRIVATE cxx_std_14)
target_link_libraries(SparkleVMA PUBLIC Vulkan::Vulkan)
target_compile_definitions(SparkleVMA PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN VK_USE_PLATFORM_WIN32_KHR=1)
