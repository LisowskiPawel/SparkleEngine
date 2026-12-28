// Imports an FBX or OBJ source scene; each stage reads one part of the parsed file into the imported scene.

#include "Assimp/AssimpImporter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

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

	bool Exists(const char* path) const override
	{
		const bool bExists = m_disk.Exists(path);
		return bExists;
	}

	char getOsSeparator() const override
	{
		const char resolvedGetOsSeparator = m_disk.getOsSeparator();
		return resolvedGetOsSeparator;
	}

	void Close(Assimp::IOStream* stream) override { m_disk.Close(stream); }

	Assimp::IOStream* Open(const char* path, const char* mode) override
	{
		auto* stream = m_disk.Open(path, mode);
		const bool bHasStream = static_cast<bool>(stream);
		if (bHasStream)
		{
			const std::wstring pathWide = Strings::ToWide(path);
			m_files.emplace_back(pathWide);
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

	// CalcTangentSpace reads the source topology and skips meshes that already have tangents.
	constexpr unsigned int importFlags = aiProcess_CalcTangentSpace | aiProcess_ValidateDataStructure | aiProcess_GlobalScale | aiProcess_ConvertToLeftHanded;

	// Assimp reads its paths as UTF-8.
	const auto& nativeFilePath = filePath.native();
	const std::string path = Strings::ToNarrow(nativeFilePath);
	const aiScene* scene = importer.ReadFile(path, importFlags);
	const bool bMissingRoot = !scene || !scene->mRootNode;
	if (bMissingRoot)
	{
		const auto errorString = importer.GetErrorString();
		const std::string errorMessage = std::format("Cannot parse Assimp source '{}' ({}).", path, errorString);
		throw Diagnostics::Error(errorMessage);
	}

	const bool bHasMNumTextures = scene->mNumTextures != 0;
	if (bHasMNumTextures)
	{
		const std::string message = std::format("Assimp source '{}' contains embedded textures. Export the images as external files and update the material references.", path);
		throw Diagnostics::Error(message);
	}

	return *scene;
}

static float ReadMetersPerUnit(const Assimp::Importer& importer)
{
	const float sourceMetersPerUnit = importer.GetPropertyFloat(AI_CONFIG_APP_SCALE_KEY, 0.0f);
	const bool bInvalidScale = !std::isfinite(sourceMetersPerUnit) || sourceMetersPerUnit <= 0.0f;
	if (bInvalidScale)
	{
		throw Diagnostics::Error("Assimp source does not provide a valid linear-unit conversion to metres.");
	}

	return sourceMetersPerUnit;
}

ImportedScene ImportAssimpScene(const std::filesystem::path& filePath, const SceneImportSettings& settings)
{
	ImportedScene importedScene;
	Assimp::Importer importer;
	importer.SetIOHandler(new SceneFiles(importedScene.SourceFiles));
	const aiScene& scene = ReadAssimpFile(importer, filePath);

	const bool bObj = Paths::GetLowercaseExtension(filePath) == L".obj";
	const float sourceMetersPerUnit = bObj ? 1.0f : ReadMetersPerUnit(importer);

	ImportAssimpMaterials(scene, filePath.parent_path(), settings.bSpecularTextureIsOrm, importedScene);
	const std::vector<AssimpSceneNode> nodes = ImportAssimpGeometry(scene, settings.bNormalMapYDown, importedScene);
	ImportAssimpSceneAttachments(scene, nodes, sourceMetersPerUnit, importedScene);

	return importedScene;
}
