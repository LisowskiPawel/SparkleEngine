#include "Cook/CookedContentReadiness.h"
#include "Core/Public/Paths/CookedAssetPaths.h"
#include "GameFramework/Public/Assets/Cooked/CookedSceneManifest.h"

#include "ToolOutputPaths.h"

#include <array>
#include <fstream>
#include <system_error>

namespace SparkleLauncher
{
	static bool HasPreparedSceneHeader(const std::filesystem::path& path)
	{
		std::ifstream stream(path, std::ios::binary);
		Assets::CookedSceneManifestHeader header{};
		return stream.read(reinterpret_cast<char*>(&header), sizeof(header)) && header.fileHeader.magic == Assets::kCookedSceneManifestMagic;
	}

	static bool ContainsCookedArtifact(const std::filesystem::path& directory, std::wstring_view extension)
	{
		std::error_code errorCode;
		if (std::filesystem::exists(directory / ".publication-incomplete", errorCode) || errorCode)
		{
			return false;
		}

		std::filesystem::recursive_directory_iterator iterator(directory, std::filesystem::directory_options::skip_permission_denied, errorCode);
		const std::filesystem::recursive_directory_iterator end;
		while (!errorCode && iterator != end)
		{
			const std::filesystem::directory_entry& entry = *iterator;
			const auto& path = entry.path();
			if (path.extension().native() == extension && !path.filename().native().starts_with(L".") && entry.is_regular_file(errorCode))
			{
				if (extension != L".sscn" || HasPreparedSceneHeader(path))
				{
					return true;
				}
			}
			iterator.increment(errorCode);
		}
		return false;
	}

	static bool CookedTexturesArePresent(const std::filesystem::path& cooked)
	{
		return !cooked.empty() && ContainsCookedArtifact(cooked / "Textures", L".stex");
	}

	static bool CookedSceneArtifactsArePresent(const std::filesystem::path& cooked)
	{
		std::error_code errorCode;

		if (cooked.empty() || std::filesystem::exists(cooked / ".publication-incomplete", errorCode) || errorCode)
		{
			return false;
		}
		return std::filesystem::is_regular_file(cooked / ".publication-lock", errorCode) && ContainsCookedArtifact(cooked / "SceneManifests", L".sscn")
		    && ContainsCookedArtifact(cooked / "Meshes", L".smsh");
	}

	static CookedShaderPublicationState InspectCookedShaderPublication(const std::filesystem::path& cookedShaderDirectory)
	{
		std::error_code errorCode;
		if (std::filesystem::exists(cookedShaderDirectory / ".publication-incomplete", errorCode) || errorCode)
		{
			return CookedShaderPublicationState::Invalid;
		}

		const std::array requiredArtifacts = {
		    Filesystem::BuildGlobalShaderMapPath(cookedShaderDirectory),
		    Filesystem::BuildCookedShaderLibraryPath(cookedShaderDirectory),
		    SparkleTools::ShaderDependencyManifestPath(cookedShaderDirectory)};

		for (const auto& artifact : requiredArtifacts)
		{
			if (!std::filesystem::is_regular_file(artifact, errorCode) || std::filesystem::file_size(artifact, errorCode) == 0 || errorCode)
			{
				return CookedShaderPublicationState::Missing;
			}
		}
		return CookedShaderPublicationState::Ready;
	}

	CookedContentReadiness InspectCookedContentReadiness(const std::filesystem::path& workspaceRoot, std::string_view projectId, std::string_view variant)
	{
		const auto outputs = variant.empty() ? SparkleTools::ResolveToolOutputPaths(workspaceRoot) : SparkleTools::ResolveToolOutputPaths(workspaceRoot, variant);
		const auto cooked = outputs.CookedProjectDirectory(projectId);
		const auto shared = outputs.SharedCookedProjectDirectory();

		return CookedContentReadiness{
		    .bMeshesReady = CookedSceneArtifactsArePresent(cooked) || CookedSceneArtifactsArePresent(shared),
		    .bTexturesReady = CookedTexturesArePresent(cooked) || CookedTexturesArePresent(shared),
		    .Shaders = cooked.empty() ? CookedShaderPublicationState::Missing : InspectCookedShaderPublication(cooked / "Shaders")};
	}
}
