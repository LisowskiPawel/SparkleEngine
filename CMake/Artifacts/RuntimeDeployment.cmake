function(sparkle_stage_runtime_files product owner)
    cmake_parse_arguments(ARG "" "DESTINATION_DIRECTORY" "FILES;DEPENDS;PRESERVE_FILES;MANAGED_FILES" ${ARGN})
    set(target "${product}${owner}Runtime")
    set(staging_root "${CMAKE_CURRENT_BINARY_DIR}/runtime-staging/${target}-$<CONFIG>")
    if (NOT ARG_DESTINATION_DIRECTORY)
        set(ARG_DESTINATION_DIRECTORY "$<TARGET_FILE_DIR:${product}>")
    endif()
    string(CONCAT manifest
            "set(SPARKLE_RUNTIME_DIRECTORY [==[${ARG_DESTINATION_DIRECTORY}]==])\n"
            "set(SPARKLE_RUNTIME_FILES [==[${ARG_FILES}]==])\n"
            "set(SPARKLE_RUNTIME_PRESERVE_FILES [==[${ARG_PRESERVE_FILES}]==])\n"
            "set(SPARKLE_RUNTIME_MANAGED_FILES [==[${ARG_MANAGED_FILES}]==])\n"
            "set(SPARKLE_RUNTIME_RECORD [==[${staging_root}.files]==])\n")
    file(GENERATE OUTPUT "${staging_root}.cmake" CONTENT "${manifest}")
    add_custom_target(${target}
            COMMAND ${SPARKLE_SOURCE_CACHE_READ_COMMAND} "${CMAKE_COMMAND}" "-DSPARKLE_RUNTIME_MANIFEST=${staging_root}.cmake"
            -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/StageRuntimeFiles.cmake"
            DEPENDS ${ARG_DEPENDS} VERBATIM)
    set_target_properties(${target} PROPERTIES FOLDER Runtime SPARKLE_READS_SOURCE_CACHE TRUE)
    add_dependencies(${product} ${target})
endfunction()

# All native products use the CRT from the same x64 toolchain.
block(PROPAGATE SPARKLE_MSVC_RUNTIME_FILES)
    file(TO_CMAKE_PATH "$ENV{VCToolsRedistDir}" redist_root)
    file(GLOB directories CONFIGURE_DEPENDS "${redist_root}/x64/Microsoft.VC*.CRT")
    list(LENGTH directories count)
    if ("$ENV{VCToolsRedistDir}" STREQUAL "" OR NOT count EQUAL 1)
        message(FATAL_ERROR "VCToolsRedistDir must identify an x64 redist root containing one Microsoft C++ CRT.")
    endif ()
    list(GET directories 0 directory)
    set(SPARKLE_MSVC_RUNTIME_FILES msvcp140.dll msvcp140_1.dll msvcp140_2.dll msvcp140_atomic_wait.dll msvcp140_codecvt_ids.dll
            vcruntime140_1.dll vcruntime140.dll concrt140.dll)
    sparkle_require_dependency_files("${directory}" ${SPARKLE_MSVC_RUNTIME_FILES})
    list(TRANSFORM SPARKLE_MSVC_RUNTIME_FILES PREPEND "${directory}/")
endblock()

function(sparkle_stage_msvc_runtime target)
    sparkle_stage_runtime_files(${target} Msvc FILES ${SPARKLE_MSVC_RUNTIME_FILES})
endfunction()

function(sparkle_stage_linked_runtime product)
    cmake_parse_arguments(ARG "" "EXCLUDE_REGEX" "FILES;MANAGED_FILES" ${ARGN})
    set(files "$<TARGET_RUNTIME_DLLS:${product}>")
    if(ARG_EXCLUDE_REGEX)
        # Excluded files belong to other staging targets.
        set(preserve "$<PATH:GET_FILENAME,$<FILTER:${files},INCLUDE,${ARG_EXCLUDE_REGEX}>>")
        set(files "$<FILTER:${files},EXCLUDE,${ARG_EXCLUDE_REGEX}>")
    endif()
    sparkle_stage_runtime_files(${product} Linked
            FILES "${files}" ${ARG_FILES}
            MANAGED_FILES ${ARG_MANAGED_FILES}
            PRESERVE_FILES "${preserve}"
            DEPENDS "${files}")
endfunction()
