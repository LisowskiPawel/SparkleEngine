# Keeps the NVIDIA Streamline integration a separately built part of the renderer, together with the runtime files it must ship.

sparkle_take_module_sources(sources streamline_sources "/Private/Streamline/")
add_library(StreamlineProviders STATIC ${streamline_sources})
sparkle_configure_native_target(StreamlineProviders)
target_include_directories(StreamlineProviders PRIVATE Private "${SPARKLE_REPOSITORY_ROOT}/Engine/Assets")
find_package(Vulkan REQUIRED)
target_link_libraries(StreamlineProviders PUBLIC SparkleCore SparkleRHI PRIVATE SparklePlatform NVIDIA::Streamline Vulkan::Headers)
target_compile_definitions(StreamlineProviders PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_precompile_headers(StreamlineProviders PRIVATE Private/PCH.h)

function(sparkle_stage_nvidia_streamline_runtime product)
    get_target_property(runtime_files NVIDIA::Streamline SPARKLE_STREAMLINE_RUNTIME_FILES)
    sparkle_stage_runtime_files(${product} Nvidia FILES ${runtime_files})
endfunction()
