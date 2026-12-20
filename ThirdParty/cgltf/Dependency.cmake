sparkle_declare_git_dependency(cgltf https://github.com/jkuhlmann/cgltf.git
        360db1a95480fe102ae9c69b27c5d101167ff5ba REQUIRED_PATHS cgltf.h LICENSE)
if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    return()
endif()
sparkle_prepare_patched_dependency_files("${cgltf_SOURCE_DIR}" "${cgltf_BINARY_DIR}"
        "${CMAKE_CURRENT_LIST_DIR}/Patches/CgltfAccessorBounds.patch" patched_source cgltf.h)
sparkle_add_vendor_library(cgltf "${patched_source}" "${CMAKE_CURRENT_LIST_DIR}/Bindings/CgltfImplementation.cpp")
target_include_directories(cgltf PUBLIC "${CMAKE_CURRENT_LIST_DIR}/Bindings")
target_compile_definitions(cgltf PRIVATE _CRT_SECURE_NO_WARNINGS)
