#include "PCH.h"

#include "Assimp/AssimpSceneReader.h"

#include "Core/Public/Diagnostics/Error.h"

#include <assimp/DefaultIOSystem.h>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>

#include <format>

class SceneInputFiles final : public Assimp::DefaultIOSystem
{
public:
	explicit SceneInputFiles(std::vector<SourceFileDependency>& files) :
	    m_files(files)
	{
	}

	bool Exists(const char* path) const override
	{
		const bool bAvailable = Assimp::DefaultIOSystem::Exists(path);
		m_files.push_back({path, bAvailable});
		return bAvailable;
	}

	Assimp::IOStream* Open(const char* path, const char* mode) override
	{
		const auto index = m_files.size();
		m_files.push_back({path, false});
		auto* stream = Assimp::DefaultIOSystem::Open(path, mode);
		m_files[index].bAvailable = stream != nullptr;
		return stream;
	}

private:
	std::vector<SourceFileDependency>& m_files;
};

constexpr unsigned int AssimpSceneReader::GetPostProcessFlags() noexcept
{
	return aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_CalcTangentSpace | aiProcess_SortByPType | aiProcess_ValidateDataStructure | aiProcess_ImproveCacheLocality
	    | aiProcess_GlobalScale | aiProcess_ConvertToLeftHanded;
}

const aiScene& AssimpSceneReader::LoadScene(const std::filesystem::path& filePath, Assimp::Importer& importer, std::vector<SourceFileDependency>& sourceFiles)
{
	importer.SetIOHandler(new SceneInputFiles(sourceFiles));
	const aiScene* scene = importer.ReadFile(filePath.string(), GetPostProcessFlags());
	if (scene == nullptr || scene->mRootNode == nullptr)
	{
		throw Diagnostics::Error(std::format("Cannot parse Assimp source '{}' ({}).", filePath.string(), importer.GetErrorString()));
	}

	return *scene;
}
