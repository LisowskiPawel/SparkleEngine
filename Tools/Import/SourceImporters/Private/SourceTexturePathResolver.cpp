#include "PCH.h"

#include "SourceTexturePathResolver.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <format>

std::filesystem::path SourceTexturePathResolver::ResolveExistingFile(const std::filesystem::path& sourceDirectory, std::string_view authoredPath)
{
	if (authoredPath.empty())
	{
		throw Diagnostics::Error(std::format("Invalid texture path '{}'.", authoredPath));
	}

	const auto path = Paths::Normalize(sourceDirectory / std::filesystem::path(authoredPath));
	std::error_code fileError;
	if (!std::filesystem::is_regular_file(path, fileError))
	{
		throw Diagnostics::Error(std::format("Texture file does not exist: '{}'.", Strings::ToNarrow(path.native())));
	}

	return path;
}
