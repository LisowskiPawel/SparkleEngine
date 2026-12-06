#pragma once

#include <cgltf.h>

cgltf_result ReadCgltfFile(const cgltf_memory_options* memory, const cgltf_file_options* file, const char* path, cgltf_size* size, void** data);
