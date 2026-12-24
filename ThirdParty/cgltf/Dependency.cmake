sparkle_prepare_dependency(git cgltf https://github.com/jkuhlmann/cgltf.git
        360db1a95480fe102ae9c69b27c5d101167ff5ba REQUIRED_PATHS cgltf.h LICENSE)
sparkle_prepare_patched_dependency_files("${cgltf_SOURCE_DIR}" "${cgltf_BINARY_DIR}"
        "${CMAKE_CURRENT_LIST_DIR}/Patches/CgltfAccessorBounds.patch" patched_source cgltf.h)
add_library(cgltf INTERFACE)
target_include_directories(cgltf SYSTEM INTERFACE "${patched_source}")
