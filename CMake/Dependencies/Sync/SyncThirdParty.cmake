# Entry point of Sync, which runs with exclusive access to the source cache.
cmake_minimum_required(VERSION 3.30)
include("${CMAKE_CURRENT_LIST_DIR}/../SourceCacheLock.cmake")
get_filename_component(sync_tree "${CMAKE_CURRENT_LIST_DIR}/../../../build/ThirdParty/Sync" ABSOLUTE)
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_LIST_DIR}" -B "${sync_tree}" -G Ninja COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${sync_tree}" --parallel 4 -- -k 0 COMMAND_ERROR_IS_FATAL ANY)
