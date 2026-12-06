#define CGLTF_IMPLEMENTATION
#include "CgltfFileRead.h"

cgltf_result ReadCgltfFile(const cgltf_memory_options* memory, const cgltf_file_options* file, const char* path, cgltf_size* size, void** data)
{
	return cgltf_default_file_read(memory, file, path, size, data);
}
