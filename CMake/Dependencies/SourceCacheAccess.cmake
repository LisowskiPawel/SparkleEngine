# Shared use of the source cache during a build: readers coexist and each build re-checks the sources it was configured with.
find_program(SPARKLE_POWERSHELL_EXECUTABLE NAMES powershell pwsh REQUIRED)
include("${CMAKE_CURRENT_LIST_DIR}/SourceCacheLock.cmake")

set(SPARKLE_SOURCE_CACHE_READ_COMMAND "${SPARKLE_POWERSHELL_EXECUTABLE}" -NoProfile -ExecutionPolicy Bypass
        -File "${SPARKLE_REPOSITORY_ROOT}/CMake/Dependencies/SourceCacheRead.ps1" "${SPARKLE_SOURCE_CACHE_LOCK_FILE}")
# Every compile, resource, assembler and link rule reads the cache under the shared lock.
list(JOIN SPARKLE_SOURCE_CACHE_READ_COMMAND "\" \"" source_cache_rule)
set_property(GLOBAL PROPERTY RULE_LAUNCH_COMPILE "\"${source_cache_rule}\"")
set_property(GLOBAL PROPERTY RULE_LAUNCH_LINK "\"${source_cache_rule}\"")

function(sparkle_add_source_admission)
    get_property(checks GLOBAL PROPERTY SPARKLE_SOURCE_ADMISSION)
    set(path "${CMAKE_BINARY_DIR}/private/SourceDependencyAdmission.cmake")
    file(CONFIGURE OUTPUT "${path}" CONTENT
            "cmake_minimum_required(VERSION 3.30)\nset(GIT_EXECUTABLE [==[${GIT_EXECUTABLE}]==])\ninclude([==[${CMAKE_CURRENT_FUNCTION_LIST_DIR}/DependencyCache.cmake]==])\n${checks}" @ONLY)
    add_custom_target(SparkleSourceDependenciesReady COMMAND ${SPARKLE_SOURCE_CACHE_READ_COMMAND} "${CMAKE_COMMAND}" -P "${path}" VERBATIM)
endfunction()

function(sparkle_require_source_admission directory)
    get_property(targets DIRECTORY "${directory}" PROPERTY BUILDSYSTEM_TARGETS)
    foreach(target IN LISTS targets)
        get_target_property(type ${target} TYPE)
        if (type MATCHES "_LIBRARY$|^EXECUTABLE$")
            add_dependencies(${target} SparkleSourceDependenciesReady)
        endif()
    endforeach()
    get_property(children DIRECTORY "${directory}" PROPERTY SUBDIRECTORIES)
    foreach (child IN LISTS children)
        sparkle_require_source_admission("${child}")
    endforeach()
endfunction()

cmake_language(DEFER CALL sparkle_add_source_admission)
cmake_language(DEFER CALL sparkle_require_source_admission "${CMAKE_SOURCE_DIR}")
cmake_language(DEFER CALL file LOCK "${SPARKLE_SOURCE_CACHE_LOCK_FILE}" RELEASE)
