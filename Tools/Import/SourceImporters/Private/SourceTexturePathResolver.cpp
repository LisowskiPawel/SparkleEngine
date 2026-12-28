// Resolves the texture path a source material authored to the file it names.

#include "SourceTexturePathResolver.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <format>
#include <system_error>

std::optional<std::filesystem::path> FindSourceTexture(const std::filesystem::path& sourceDirectory, std::string_view authoredPath)
{
	std::filesystem::path path = Paths::Normalize(sourceDirectory / Strings::ToWide(authoredPath));
	std::error_code fileError;
	if (std::filesystem::is_regular_file(path, fileError))
	{
		return path;
	}
	// NVIDIA's RTXPT Kitchen names PNG and JPEG images but ships them as DDS files of the same name. Its loader looks for
	// those too (Donut, GltfImporter.cpp, c_SearchForDds).
	path.replace_extension(".dds");
	if (std::filesystem::is_regular_file(path, fileError))
	{
		return path;
	}
	return std::nullopt;
}

std::filesystem::path ResolveSourceTexturePath(const std::filesystem::path& sourceDirectory, std::string_view authoredPath)
{
	const std::optional<std::filesystem::path> path = FindSourceTexture(sourceDirectory, authoredPath);
	if (!path)
	{
		throw Diagnostics::Error(std::format("texture file does not exist: '{}' in '{}'", authoredPath, Strings::ToNarrow(sourceDirectory.native())));
	}
	return *path;
}
