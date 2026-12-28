# Keeps NVIDIA's features a separately built part of the renderer, the only one that sees their SDK, together with the files they ship.

sparkle_take_module_sources(sources nvidia_sources "/NVIDIA/")
add_library(NvidiaIntegrations STATIC ${nvidia_sources})
sparkle_configure_native_target(NvidiaIntegrations)
target_include_directories(NvidiaIntegrations PRIVATE Private "${SPARKLE_REPOSITORY_ROOT}/Engine/Assets")
find_package(Vulkan REQUIRED)
target_link_libraries(NvidiaIntegrations PUBLIC SparkleCore SparkleRHI PRIVATE SparkleAssets SparklePlatform SparkleGameFramework NVIDIA::Streamline Vulkan::Headers)
target_compile_definitions(NvidiaIntegrations PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
# Tools link the renderer for its shader declarations and ship no Streamline files.
target_link_libraries(NvidiaIntegrations INTERFACE delayimp)
target_link_options(NvidiaIntegrations INTERFACE /DELAYLOAD:sl.interposer.dll)
target_precompile_headers(NvidiaIntegrations PRIVATE Private/PCH.h)

function(sparkle_stage_nvidia_streamline_runtime product)
    get_target_property(runtime_files NVIDIA::Streamline SPARKLE_STREAMLINE_RUNTIME_FILES)
    sparkle_stage_runtime_files(${product} Nvidia FILES ${runtime_files})
endfunction()
