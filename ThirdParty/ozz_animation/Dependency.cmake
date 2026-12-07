set(SPARKLE_OZZ_ANIMATION_REVISION 744eb9d99f606eda849acb0b1204f7a3dc20bca1)
set(_ozz_patch "${CMAKE_CURRENT_LIST_DIR}/Patches/OzzFullWidthAnimationKeys.patch")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_ozz_patch}")
file(SHA256 "${_ozz_patch}" _ozz_patch_hash)

sparkle_declare_git_dependency(ozz_animation
    https://github.com/guillaumeblanc/ozz-animation.git
    ${SPARKLE_OZZ_ANIMATION_REVISION}
    ID ozz_animation VERSION "0.17.0 + patch-sha256:${_ozz_patch_hash}" PACKAGE_NAME "ozz-animation" LICENSE_ID "MIT"
    REQUIRED_PATHS CMakeLists.txt LICENSE.md include/ozz/animation/runtime/skeleton.h include/ozz/animation/runtime/animation.h include/ozz/animation/runtime/sampling_job.h include/ozz/animation/offline/skeleton_builder.h include/ozz/animation/offline/animation_builder.h include/ozz/base/memory/allocator.h)

if(SPARKLE_SOURCE_DEPENDENCY_METADATA_ONLY OR SPARKLE_SOURCE_DEPENDENCY_WORKER)
    return()
endif()

function(sparkle_add_ozz_animation)
    set(BUILD_SHARED_LIBS OFF)
    set(ozz_build_tools OFF)
    set(ozz_build_fbx OFF)
    set(ozz_build_gltf OFF)
    set(ozz_build_data OFF)
    set(ozz_build_samples OFF)
    set(ozz_build_howtos OFF)
    set(ozz_build_tests OFF)
    set(ozz_build_msvc_rt_dll ON)
    # Build writer, sampler and public archive traits from one patched source tree.
    file(GLOB_RECURSE _ozz_build_files RELATIVE "${ozz_animation_SOURCE_DIR}" CONFIGURE_DEPENDS
        "${ozz_animation_SOURCE_DIR}/build-utils/*"
        "${ozz_animation_SOURCE_DIR}/include/*"
        "${ozz_animation_SOURCE_DIR}/src/*")
    sparkle_prepare_patched_dependency_files("${ozz_animation_SOURCE_DIR}" "${ozz_animation_BINARY_DIR}" "${_ozz_patch}"
        _ozz_build_source CMakeLists.txt CHANGES.md LICENSE.md README.md ${_ozz_build_files})
    sparkle_add_dependency_subdirectory("${_ozz_build_source}" "${ozz_animation_BINARY_DIR}" EXCLUDE_FROM_ALL)
    foreach(target IN ITEMS ozz_base ozz_animation ozz_animation_offline)
        # Upstream passes -Wall on its Clang path. clang-cl interprets it as /Wall.
        get_target_property(options ${target} COMPILE_OPTIONS)
        list(REMOVE_ITEM options -Wall)
        set_target_properties(${target} PROPERTIES
            FOLDER "ThirdParty/ozz_animation"
            COMPILE_OPTIONS "${options}"
            COMPILE_WARNING_AS_ERROR OFF
            MSVC_RUNTIME_LIBRARY "${CMAKE_MSVC_RUNTIME_LIBRARY}")
        target_compile_options(${target} PRIVATE /W4)

        sparkle_add_dependency_source_package(${target} ozz_animation)
    endforeach()
endfunction()
sparkle_add_ozz_animation()
