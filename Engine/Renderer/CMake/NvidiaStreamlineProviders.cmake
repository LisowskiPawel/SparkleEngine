file(GLOB_RECURSE SPARKLE_RENDERER_UPSCALING_NVIDIA_DLSS_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Upscaling/NvidiaDlss/*.cpp
)

file(GLOB_RECURSE SPARKLE_RENDERER_UPSCALING_NVIDIA_DLSS_HEADERS CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Upscaling/NvidiaDlss/*.h
)

file(GLOB_RECURSE SPARKLE_RENDERER_NVIDIA_RAY_RECONSTRUCTION_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/RayReconstruction/NvidiaDlssRayReconstruction/*.cpp
)

file(GLOB_RECURSE SPARKLE_RENDERER_NVIDIA_RAY_RECONSTRUCTION_HEADERS CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/RayReconstruction/NvidiaDlssRayReconstruction/*.h
)

file(GLOB_RECURSE SPARKLE_RENDERER_STREAMLINE_SHARED_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Streamline/*.cpp
)

file(GLOB_RECURSE SPARKLE_RENDERER_STREAMLINE_SHARED_HEADERS CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/Streamline/*.h
)

set(SPARKLE_RENDERER_NVIDIA_STREAMLINE_PROVIDER_SOURCES
    ${SPARKLE_RENDERER_UPSCALING_NVIDIA_DLSS_SOURCES}
    ${SPARKLE_RENDERER_NVIDIA_RAY_RECONSTRUCTION_SOURCES}
    ${SPARKLE_RENDERER_STREAMLINE_SHARED_SOURCES}
)

set(SPARKLE_RENDERER_NVIDIA_STREAMLINE_PROVIDER_HEADERS
    ${SPARKLE_RENDERER_UPSCALING_NVIDIA_DLSS_HEADERS}
    ${SPARKLE_RENDERER_NVIDIA_RAY_RECONSTRUCTION_HEADERS}
    ${SPARKLE_RENDERER_STREAMLINE_SHARED_HEADERS}
)

list(FILTER SPARKLE_RENDERER_PRIVATE_SOURCES EXCLUDE REGEX "/Private/Upscaling/NvidiaDlss/")
list(FILTER SPARKLE_RENDERER_PRIVATE_SOURCES EXCLUDE REGEX "/Private/RayReconstruction/NvidiaDlssRayReconstruction/")
list(FILTER SPARKLE_RENDERER_PRIVATE_SOURCES EXCLUDE REGEX "/Private/Streamline/")
list(FILTER SPARKLE_RENDERER_PRIVATE_HEADERS EXCLUDE REGEX "/Private/Upscaling/NvidiaDlss/")
list(FILTER SPARKLE_RENDERER_PRIVATE_HEADERS EXCLUDE REGEX "/Private/RayReconstruction/NvidiaDlssRayReconstruction/")
list(FILTER SPARKLE_RENDERER_PRIVATE_HEADERS EXCLUDE REGEX "/Private/Streamline/")

add_library(SparkleRendererNvidiaStreamlineProviders STATIC
    ${SPARKLE_RENDERER_NVIDIA_STREAMLINE_PROVIDER_SOURCES}
    ${SPARKLE_RENDERER_NVIDIA_STREAMLINE_PROVIDER_HEADERS}
)

target_include_directories(SparkleRendererNvidiaStreamlineProviders
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/Private
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Public
        ${CMAKE_CURRENT_SOURCE_DIR}/..
        ${CMAKE_CURRENT_SOURCE_DIR}/../Core/Public/Diagnostics
)

target_compile_features(SparkleRendererNvidiaStreamlineProviders PUBLIC cxx_std_20)
sparkle_configure_native_target(SparkleRendererNvidiaStreamlineProviders)

target_link_libraries(SparkleRendererNvidiaStreamlineProviders
    PUBLIC
        SparkleCore
        SparkleRHI
    PRIVATE
        SparklePlatform
        NVIDIA::Streamline
)

target_precompile_headers(SparkleRendererNvidiaStreamlineProviders PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Private/PCH.h
)

function(sparkle_stage_nvidia_streamline_runtime product_target)
    if(NOT TARGET ${product_target})
        message(FATAL_ERROR "Unknown Sparkle product target '${product_target}'")
    endif()

    if(NOT TARGET NVIDIA::Streamline)
        message(FATAL_ERROR "NVIDIA Streamline SDK target is unavailable for ${product_target}")
    endif()
    sparkle_target_source_package_dependencies(${product_target} NVIDIA::Streamline)
    get_target_property(_runtime_files NVIDIA::Streamline SPARKLE_STREAMLINE_RUNTIME_FILES)
    get_target_property(_notice_sources NVIDIA::Streamline SPARKLE_STREAMLINE_NOTICE_FILES)
    if(_runtime_files STREQUAL "_runtime_files-NOTFOUND" OR NOT _notice_sources)
        message(FATAL_ERROR "NVIDIA Streamline SDK deployment metadata is unavailable for ${product_target}")
    endif()

    foreach(_notice_source IN LISTS _notice_sources)
        if(NOT EXISTS "${_notice_source}")
            message(FATAL_ERROR "NVIDIA Streamline runtime notice is missing: '${_notice_source}'")
        endif()
    endforeach()

    foreach(runtime_dll IN LISTS _runtime_files)
        if(NOT EXISTS "${runtime_dll}")
            message(FATAL_ERROR "NVIDIA Streamline runtime DLL is missing: '${runtime_dll}'")
        endif()
    endforeach()
    set(_staging_files ${_runtime_files})
    set(_notice_paths Notices/NVIDIA/README.md)
    foreach(_notice IN LISTS _notice_sources)
        get_filename_component(_name "${_notice}" NAME)
        list(APPEND _staging_files "${_notice}|Notices/NVIDIA/${_name}")
        list(APPEND _notice_paths "Notices/NVIDIA/${_name}")
    endforeach()
    list(APPEND _staging_files "${SPARKLE_REPOSITORY_ROOT}/CMake/Notices/NVIDIA/README.md|Notices/NVIDIA/README.md")
    sparkle_stage_runtime_files(${product_target} Nvidia FILES ${_staging_files})
    set_property(TARGET ${product_target} APPEND PROPERTY SPARKLE_RUNTIME_SUPPORT_FILES
        "$<PATH:GET_FILENAME,${_runtime_files}>")
    set_property(TARGET ${product_target} APPEND PROPERTY SPARKLE_RUNTIME_NOTICE_FILES ${_notice_paths})
endfunction()
