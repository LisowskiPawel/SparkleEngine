#pragma once

#include "Types/SourceFileDependency.h"

#include <filesystem>
#include <vector>

struct cgltf_data;

class GltfScene final
{
public:
	GltfScene(const std::filesystem::path& filePath, std::vector<SourceFileDependency>& sourceFiles);
	~GltfScene();
	GltfScene(const GltfScene&) = delete;
	GltfScene& operator=(const GltfScene&) = delete;

	const cgltf_data& GetData() const noexcept { return *m_data; }

private:
	cgltf_data* m_data = nullptr;
};
