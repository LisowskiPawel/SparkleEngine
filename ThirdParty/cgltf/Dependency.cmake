sparkle_prepare_dependency(git cgltf https://github.com/jkuhlmann/cgltf.git
        360db1a95480fe102ae9c69b27c5d101167ff5ba)
add_library(cgltf INTERFACE)
target_include_directories(cgltf SYSTEM INTERFACE "${cgltf_SOURCE_DIR}")
