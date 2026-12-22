set(SPARKLE_ENKITS_REVISION "0289cf6ffce86697e1f46cb4eeca1c946bffec71")
set(SPARKLE_ENKITS_REQUIRED_PATHS
    CMakeLists.txt License.txt README.md src/TaskScheduler.h src/LockLessMultiReadPipe.h
        src/TaskScheduler.cpp)

set(_sparkle_enkits_patch "${CMAKE_CURRENT_LIST_DIR}/Patches/enkiTS-sparkle-runtime.patch")
sparkle_verify_pinned_file("${_sparkle_enkits_patch}" 02cb0408faf114f19d45fb459c02c76e22491a7b5453ae155952c958f66f4aad)

sparkle_declare_git_dependency(enkits https://github.com/dougbinks/enkiTS.git
    ${SPARKLE_ENKITS_REVISION}
        REQUIRED_PATHS ${SPARKLE_ENKITS_REQUIRED_PATHS} CLONE_OPTIONS GIT_CONFIG core.autocrlf=false)
if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    return()
endif()

sparkle_prepare_patched_dependency_files("${enkits_SOURCE_DIR}" "${enkits_BINARY_DIR}" "${_sparkle_enkits_patch}"
        _source ${SPARKLE_ENKITS_REQUIRED_PATHS})
sparkle_verify_pinned_file("${_source}/src/TaskScheduler.cpp" 0840fd001a3525357709ba924de1c2362ecfd1e310cb35abcadc6638c2c377d3)
foreach (path IN LISTS SPARKLE_ENKITS_REQUIRED_PATHS)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_source}/${path}")
endforeach ()

set(ENKITS_BUILD_C_INTERFACE OFF)
set(ENKITS_BUILD_SHARED ON)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
sparkle_add_dependency_subdirectory("${_source}" "${enkits_BINARY_DIR}/native" EXCLUDE_FROM_ALL OFF ENKITS_BUILD_EXAMPLES ENKITS_INSTALL ENKITS_SANITIZE)
set_target_properties(enkiTS PROPERTIES FOLDER "ThirdParty/enkits"
        MSVC_RUNTIME_LIBRARY "${CMAKE_MSVC_RUNTIME_LIBRARY}")
