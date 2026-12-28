// Imports an FBX or OBJ source scene; each stage reads one part of the parsed file into the imported scene.

#include "Assimp/AssimpImporter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Core/Public/Paths/PathUtils.h"

#include <assimp/DefaultIOSystem.h>
#include <assimp/Importer.hpp>
#include <assimp/config.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <cmath>
#include <format>

// Include sidecars such as OBJ material libraries in the incremental cook record.
class SceneFiles final : public Assimp::IOSystem
{
public:
	explicit SceneFiles(std::vector<std::filesystem::path>& files) :
		m_files(files)
	{
	}

	bool Exists(const char* path) const override { return m_disk.Exists(path); }

	char getOsSeparator() const override { return m_disk.getOsSeparator(); }

	void Close(Assimp::IOStream* stream) override { m_disk.Close(stream); }

	Assimp::IOStream* Open(const char* path, const char* mode) override
	{
		auto* stream = m_disk.Open(path, mode);
		if (stream)
		{
			m_files.emplace_back(Strings::ToWide(path));
		}
		return stream;
	}

private:
	Assimp::DefaultIOSystem m_disk;
	std::vector<std::filesystem::path>& m_files;
};

static const aiScene& ReadAssimpFile(Assimp::Importer& importer, const std::filesystem::path& filePath)
{
	importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS, false);
	importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_READ_ANIMATIONS, false);
	constexpr unsigned int importFlags = aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_CalcTangentSpace | aiProcess_SortByPType | aiProcess_ValidateDataStructure
		| aiProcess_ImproveCacheLocality | aiProcess_GlobalScale | aiProcess_ConvertToLeftHanded;
	// Assimp reads its paths as UTF-8.
	const std::string path = Strings::ToNarrow(filePath.native());
	const aiScene* scene = importer.ReadFile(path, importFlags);
	if (!scene || !scene->mRootNode)
	{
		throw Diagnostics::Error(std::format("Cannot parse Assimp source '{}' ({}).", path, importer.GetErrorString()));
	}
	if (scene->mNumTextures != 0)
	{
		throw Diagnostics::Error(std::format("Assimp source '{}' contains embedded textures. Export the images as external files and update the material references.", path));
	}
	return *scene;
}

static float ReadMetersPerUnit(const Assimp::Importer& importer)
{
	const float sourceMetersPerUnit = importer.GetPropertyFloat(AI_CONFIG_APP_SCALE_KEY, 0.0f);
	if (!std::isfinite(sourceMetersPerUnit) || sourceMetersPerUnit <= 0.0f)
	{
		throw Diagnostics::Error("Assimp source does not provide a valid linear-unit conversion to metres.");
	}
	return sourceMetersPerUnit;
}

ImportedScene ImportAssimpScene(const std::filesystem::path& filePath)
{
	ImportedScene importedScene;
	Assimp::Importer importer;
	importer.SetIOHandler(new SceneFiles(importedScene.sourceFiles));
	const aiScene& scene = ReadAssimpFile(importer, filePath);
	const bool bObj = Paths::GetLowercaseExtension(filePath) == L".obj";
	const float sourceMetersPerUnit = bObj ? 1.0f : ReadMetersPerUnit(importer);

	ImportAssimpMaterials(scene, filePath.parent_path(), importedScene);
	const std::vector<AssimpSceneNode> nodes = ImportAssimpGeometry(scene, importedScene);
	ImportAssimpSceneAttachments(scene, nodes, sourceMetersPerUnit, importedScene);
	return importedScene;
}
