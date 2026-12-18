cmake_minimum_required(VERSION 3.30)
include("${CMAKE_CURRENT_LIST_DIR}/../DependencyCache.cmake")
get_filename_component(workspace "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(sync_tree "${workspace}/build/${SPARKLE_THIRD_PARTY_BUILD_SUBDIRECTORY}/Sync")

file(LOCK "${workspace}/.sparkle-source-cache.lock" GUARD PROCESS TIMEOUT 0 RESULT_VARIABLE cache_lock)
if(NOT cache_lock STREQUAL "0")
    message(FATAL_ERROR "The source dependency cache is busy. Retry Sync after the current build, configure or Clean finishes.")
endif()

if(DEFINED ENV{SPARKLE_NINJA_EXE})
    set(ninja "-DCMAKE_MAKE_PROGRAM=$ENV{SPARKLE_NINJA_EXE}")
endif()
execute_process(
    COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_LIST_DIR}" -B "${sync_tree}" -G Ninja ${ninja}
    COMMAND_ERROR_IS_FATAL ANY)
execute_process(
    COMMAND "${CMAKE_COMMAND}" --build "${sync_tree}" --parallel 4 -- -k 0
    COMMAND_ERROR_IS_FATAL ANY)
