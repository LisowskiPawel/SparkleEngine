# Runtime files and their distribution notices are staged together.
function(sparkle_record_runtime_targets directory)
    get_property(targets DIRECTORY "${directory}" PROPERTY BUILDSYSTEM_TARGETS)
    foreach(target IN LISTS targets)
        get_target_property(type ${target} TYPE)
        if(type MATCHES "^(SHARED_LIBRARY|MODULE_LIBRARY)$")
            set_property(TARGET ${target} PROPERTY INTERFACE_SPARKLE_RUNTIME_TARGETS "${target}")
        endif()
    endforeach()
    get_property(subdirectories DIRECTORY "${directory}" PROPERTY SUBDIRECTORIES)
    foreach(subdirectory IN LISTS subdirectories)
        sparkle_record_runtime_targets("${subdirectory}")
    endforeach()
endfunction()
cmake_language(DEFER CALL sparkle_record_runtime_targets "${CMAKE_SOURCE_DIR}")

function(sparkle_stage_runtime_files product_target owner_name)
    cmake_parse_arguments(ARG "" "DESTINATION_DIRECTORY" "FILES;DEPENDS;PRESERVE_FILES" ${ARGN})
    set(staging_name "${product_target}${owner_name}Runtime")
    set(staging_root "${CMAKE_CURRENT_BINARY_DIR}/runtime-staging/${staging_name}")
    set(manifest "${staging_root}-$<CONFIG>.cmake")
    set(destination "${ARG_DESTINATION_DIRECTORY}")
    if(NOT destination)
        set(destination "$<TARGET_FILE_DIR:${product_target}>")
    endif()
    file(GENERATE OUTPUT "${manifest}" CONTENT
        "set(SPARKLE_RUNTIME_DIRECTORY [==[${destination}]==])\nset(SPARKLE_RUNTIME_FILES [==[${ARG_FILES}]==])\nset(SPARKLE_RUNTIME_PRESERVE_FILES [==[${ARG_PRESERVE_FILES}]==])\nset(SPARKLE_RUNTIME_RECORD [==[${staging_root}-$<CONFIG>.files]==])\n")
    add_custom_target(${staging_name}
        COMMAND "${SPARKLE_POWERSHELL_EXECUTABLE}" -NoProfile -ExecutionPolicy Bypass
            -File "${SPARKLE_REPOSITORY_ROOT}/CMake/Dependencies/SourceCacheRead.ps1"
            "${SPARKLE_SOURCE_CACHE_LOCK_FILE}" ${CMAKE_COMMAND} "-DSPARKLE_RUNTIME_MANIFEST=${manifest}"
            -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/StageRuntimeFiles.cmake"
        DEPENDS ${ARG_DEPENDS}
        VERBATIM)
    set_target_properties(${staging_name} PROPERTIES FOLDER "Runtime" SPARKLE_READS_SOURCE_CACHE TRUE)
    add_dependencies(${product_target} ${staging_name})
endfunction()

function(sparkle_stage_msvc_runtime target_name)
    get_target_property(_sparkle_target_type ${target_name} TYPE)
    if(MSVC AND _sparkle_target_type MATCHES "^(EXECUTABLE|SHARED_LIBRARY|MODULE_LIBRARY)$")
        if("$ENV{VCToolsRedistDir}" STREQUAL "")
            message(FATAL_ERROR "Set VCToolsRedistDir to the x64 Microsoft C++ redistributable root in the build environment.")
        endif()
        file(TO_CMAKE_PATH "$ENV{VCToolsRedistDir}" redist_root)
        file(GLOB runtime_directories CONFIGURE_DEPENDS "${redist_root}/x64/Microsoft.VC*.CRT")
        list(LENGTH runtime_directories runtime_directory_count)
        if(NOT runtime_directory_count EQUAL 1)
            message(FATAL_ERROR "Expected one x64 Microsoft C++ CRT directory under '${redist_root}/x64'. Check VCToolsRedistDir.")
        endif()
        set(runtime_files)
        foreach(name IN ITEMS msvcp140.dll msvcp140_1.dll msvcp140_2.dll msvcp140_atomic_wait.dll msvcp140_codecvt_ids.dll
                              vcruntime140_1.dll vcruntime140.dll concrt140.dll)
            list(APPEND runtime_files "${runtime_directories}/${name}")
        endforeach()
        sparkle_stage_runtime_files(${target_name} Msvc FILES ${runtime_files})
        set_property(TARGET ${target_name} PROPERTY SPARKLE_MSVC_RUNTIME_FILES "${runtime_files}")
        set(runtime_identity)
        foreach(input IN LISTS runtime_files)
            if(NOT EXISTS "${input}")
                message(FATAL_ERROR "Microsoft C++ runtime DLL is missing: '${input}'. Check VCToolsRedistDir.")
            endif()
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${input}")
            file(SHA256 "${input}" hash)
            string(APPEND runtime_identity "${hash}\n")
        endforeach()
        string(SHA256 runtime_identity "${runtime_identity}")
        sparkle_add_source_package(${target_name} "Microsoft Visual C++ runtime" "sha256:${runtime_identity}"
            LicenseRef-Microsoft-Visual-Cpp-Runtime)
    endif()
endfunction()

function(sparkle_stage_linked_runtime product_target)
    cmake_parse_arguments(ARG "" "EXCLUDE_REGEX" "" ${ARGN})
    set(runtime_files "$<TARGET_RUNTIME_DLLS:${product_target}>")
    set(preserved_files)
    if(ARG_EXCLUDE_REGEX)
        # Transfer files to their explicit owner without deleting its concurrent staging.
        set(preserved_files "$<PATH:GET_FILENAME,$<FILTER:${runtime_files},INCLUDE,${ARG_EXCLUDE_REGEX}>>")
        set(runtime_files "$<FILTER:${runtime_files},EXCLUDE,${ARG_EXCLUDE_REGEX}>")
    endif()
    set_property(TARGET ${product_target} APPEND PROPERTY TRANSITIVE_LINK_PROPERTIES SPARKLE_RUNTIME_TARGETS)
    set_property(TARGET ${product_target} APPEND PROPERTY SPARKLE_RUNTIME_SUPPORT_FILES
        "$<PATH:GET_FILENAME,$<TARGET_RUNTIME_DLLS:${product_target}>>")
    sparkle_stage_runtime_files(${product_target} Linked
        FILES "${runtime_files}"
        PRESERVE_FILES "${preserved_files}"
        DEPENDS "$<TARGET_GENEX_EVAL:${product_target},$<TARGET_PROPERTY:${product_target},SPARKLE_RUNTIME_TARGETS>>")
endfunction()
