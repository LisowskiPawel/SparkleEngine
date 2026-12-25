# Sync: acquires every pinned third-party source into the shared cache.
cmake_minimum_required(VERSION 3.30)
project(SparkleSourceDependencySync LANGUAGES NONE)

if(DEFINED SPARKLE_SOURCE_DEPENDENCY_WORKER)
    include(FetchContent)
    include("${CMAKE_CURRENT_LIST_DIR}/../DependencySetup.cmake" NO_POLICY_SCOPE)
    include("${CMAKE_CURRENT_LIST_DIR}/../../../ThirdParty/${SPARKLE_SOURCE_DEPENDENCY_WORKER}/Dependency.cmake")
    return()
endif()

# SyncThirdParty.cmake holds the source-cache writer lock until Ninja settles the workers.
include("${CMAKE_CURRENT_LIST_DIR}/../SourceDependencyNames.cmake")
foreach (dependency IN LISTS SPARKLE_SUITE_DEPENDENCIES SPARKLE_RHI_ALLOCATORS)
    add_custom_target("sync-${dependency}" ALL
            COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_LIST_DIR}" -B "${CMAKE_BINARY_DIR}/${dependency}" -G Ninja
            "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}" "-DSPARKLE_SOURCE_DEPENDENCY_WORKER=${dependency}"
        COMMENT "Sync ${dependency}"
        VERBATIM)
endforeach()
