# Staging of the runtime files a product needs beside its executable.
function(sparkle_stage_runtime_files product owner)
    cmake_parse_arguments(ARG "" "DESTINATION_DIRECTORY" "FILES;DEPENDS" ${ARGN})
    set(target "${product}${owner}Runtime")
    set(staging_root "${CMAKE_CURRENT_BINARY_DIR}/runtime-staging/${target}-$<CONFIG>")
    if (NOT ARG_DESTINATION_DIRECTORY)
        set(ARG_DESTINATION_DIRECTORY "$<TARGET_FILE_DIR:${product}>")
    endif()
    file(GENERATE OUTPUT "${staging_root}.cmake" CONTENT
            "set(root [==[${ARG_DESTINATION_DIRECTORY}]==])\nset(files [==[${ARG_FILES}]==])\nset(record [==[${staging_root}.files]==])\n")
    add_custom_target(${target}
            COMMAND ${SPARKLE_SOURCE_CACHE_READ_COMMAND} "${CMAKE_COMMAND}" "-DSPARKLE_RUNTIME_MANIFEST=${staging_root}.cmake"
            -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/StageRuntimeFiles.cmake"
            DEPENDS ${ARG_DEPENDS} VERBATIM)
    set_target_properties(${target} PROPERTIES FOLDER Runtime)
    add_dependencies(${target} SparkleSourceDependenciesReady)
    add_dependencies(${product} ${target})
endfunction()

# All native products use the CRT from the same x64 toolchain.
file(TO_CMAKE_PATH "$ENV{VCToolsRedistDir}" redist_root)
file(GLOB SPARKLE_MSVC_RUNTIME_FILES CONFIGURE_DEPENDS "${redist_root}/x64/Microsoft.VC*.CRT/*.dll")
if (NOT SPARKLE_MSVC_RUNTIME_FILES)
    message(FATAL_ERROR "VCToolsRedistDir must identify an x64 redist root containing the Microsoft C++ CRT.")
endif ()

function(sparkle_stage_linked_runtime product)
    cmake_parse_arguments(ARG "" "EXCLUDE_REGEX" "FILES" ${ARGN})
    set(files "$<TARGET_RUNTIME_DLLS:${product}>")
    if(ARG_EXCLUDE_REGEX)
        # Excluded files belong to other staging targets.
        set(files "$<FILTER:${files},EXCLUDE,${ARG_EXCLUDE_REGEX}>")
    endif()
    sparkle_stage_runtime_files(${product} Linked FILES "${files}" ${ARG_FILES} ${SPARKLE_MSVC_RUNTIME_FILES} DEPENDS "${files}")
endfunction()
