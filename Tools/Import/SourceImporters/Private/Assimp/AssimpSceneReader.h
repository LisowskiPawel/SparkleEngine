#pragma once

#include <assimp/Importer.hpp>
#include <assimp/scene.h>

#include "Types/SourceFileDependency.h"

#include <filesystem>
#include <vector>

class AssimpSceneReader final
{
public:
	static const aiScene& LoadScene(const std::filesystem::path& filePath, Assimp::Importer& importer, std::vector<SourceFileDependency>& sourceFiles);

private:
	static constexpr unsigned int GetPostProcessFlags() noexcept;
};
