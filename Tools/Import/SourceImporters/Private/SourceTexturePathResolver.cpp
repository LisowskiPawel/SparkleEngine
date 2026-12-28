// Resolves external images and makes embedded image bytes available to the file-based cooker.

#include "SourceTexturePathResolver.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Hash/FnvHash.h"
#include "SourceImporters/Public/SourceSceneImporter.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <format>
#include <system_error>

std::filesystem::path ResolveSourceTexturePath(const std::filesystem::path& sourceDirectory, std::string_view authoredPath)
{
	const auto path = Paths::Normalize(sourceDirectory / Strings::ToWide(authoredPath));
	std::error_code fileError;
	const bool bIsRegularFile = std::filesystem::is_regular_file(path, fileError);
	if (!bIsRegularFile)
	{
		const auto& nativeSourceDirectory = sourceDirectory.native();
		const std::string sourceDirectoryText = Strings::ToNarrow(nativeSourceDirectory);
		const std::string message = std::format("texture file does not exist: '{}' in '{}'", authoredPath, sourceDirectoryText);
		throw Diagnostics::Error(message);
	}

	return path;
}

static std::filesystem::path EmbeddedImageDirectory()
{
	const auto embeddedImageDirectory = Filesystem::GetCookedAssetRootPath().parent_path() / "Intermediate" / "EmbeddedImages";
	return embeddedImageDirectory;
}

bool IsEmbeddedImage(const std::filesystem::path& path)
{
	const bool bEmbeddedImage = path.parent_path() == EmbeddedImageDirectory();
	return bEmbeddedImage;
}

std::filesystem::path ExtractEmbeddedImage(std::string_view bytes, std::string_view extension)
{
	const auto hash = Hash::Fnv1a64(bytes);
	const auto name = std::format("{:016x}.{}", hash, extension);
	const auto path = EmbeddedImageDirectory() / name;

	const bool bInvalidFile = !std::filesystem::is_regular_file(path) || Files::ReadFileText(path) != bytes;
	if (bInvalidFile)
	{
		Files::WriteFileTextAtomic(path, bytes);
	}

	return path;
}
