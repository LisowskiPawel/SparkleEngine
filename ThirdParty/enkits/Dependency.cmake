set(SPARKLE_ENKITS_REVISION "0289cf6ffce86697e1f46cb4eeca1c946bffec71")
set(SPARKLE_ENKITS_REQUIRED_PATHS
    CMakeLists.txt License.txt README.md src/TaskScheduler.h src/LockLessMultiReadPipe.h
    src/TaskScheduler.cpp src/TaskScheduler_c.h src/TaskScheduler_c.cpp)

set(_sparkle_enkits_patch "${CMAKE_CURRENT_LIST_DIR}/Patches/enkiTS-sparkle-runtime.patch")
sparkle_verify_pinned_file("${_sparkle_enkits_patch}" bdb895285a2e8bfecbf7a7aa981aba91e517b6737fd0ca6cc54429df6beeda29)

sparkle_declare_git_dependency(enkits https://github.com/dougbinks/enkiTS.git
    ${SPARKLE_ENKITS_REVISION}
        REQUIRED_PATHS ${SPARKLE_ENKITS_REQUIRED_PATHS} CLONE_OPTIONS GIT_CONFIG core.autocrlf=false)
if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    return()
endif()

include("${CMAKE_CURRENT_LIST_DIR}/RuntimeSource.cmake")

set(_source "${enkits_BINARY_DIR}/source")
sparkle_prepare_enkits_source("${_source}")

set(ENKITS_BUILD_C_INTERFACE ON)
set(ENKITS_BUILD_SHARED ON)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
sparkle_add_dependency_subdirectory("${_source}" "${enkits_BINARY_DIR}/native" EXCLUDE_FROM_ALL OFF ENKITS_BUILD_EXAMPLES ENKITS_INSTALL ENKITS_SANITIZE)
set_property(SOURCE "${_source}/src/TaskScheduler_c.cpp"
        TARGET_DIRECTORY enkiTS APPEND PROPERTY COMPILE_OPTIONS /EHc-)
set_target_properties(enkiTS PROPERTIES FOLDER "ThirdParty/enkits"
        MSVC_RUNTIME_LIBRARY "${CMAKE_MSVC_RUNTIME_LIBRARY}")
