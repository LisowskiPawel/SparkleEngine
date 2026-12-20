cmake_minimum_required(VERSION 3.30)
project(SparkleSourceDependencySync LANGUAGES NONE)

get_filename_component(SPARKLE_REPOSITORY_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
include("${CMAKE_CURRENT_LIST_DIR}/../DependencyCache.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../SourceDependencyNames.cmake")
set(source_dependencies ${SPARKLE_SUITE_DEPENDENCIES} ${SPARKLE_RHI_ALLOCATORS})
set(sync_tree "${SPARKLE_REPOSITORY_ROOT}/build/ThirdParty/Sync")

if(DEFINED SPARKLE_SOURCE_DEPENDENCY_WORKER)
    if (NOT SPARKLE_SOURCE_DEPENDENCY_WORKER IN_LIST source_dependencies OR
       NOT CMAKE_BINARY_DIR STREQUAL "${sync_tree}/${SPARKLE_SOURCE_DEPENDENCY_WORKER}")
        message(FATAL_ERROR "Invalid dependency worker directory or recipe.")
    endif()
    include(FetchContent)
    include("${CMAKE_CURRENT_LIST_DIR}/../DependencySetup.cmake" NO_POLICY_SCOPE)
    include("${SPARKLE_REPOSITORY_ROOT}/ThirdParty/${SPARKLE_SOURCE_DEPENDENCY_WORKER}/Dependency.cmake")
    return()
endif()

if(NOT CMAKE_BINARY_DIR STREQUAL sync_tree)
    message(FATAL_ERROR "Run SyncThirdParty.bat from the source checkout.")
endif()

# SyncThirdParty.cmake holds the source-cache writer lock until Ninja settles the workers.
foreach (dependency IN LISTS source_dependencies)
    add_custom_target("sync-${dependency}" ALL
        COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_LIST_DIR}" -B "${sync_tree}/${dependency}" -G Ninja
            "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}" "-DSPARKLE_SOURCE_DEPENDENCY_WORKER=${dependency}"
        COMMENT "Sync ${dependency}"
        VERBATIM)
endforeach()
