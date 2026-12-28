// Resolves the texture path a source material authored to the file it names.

#include "SourceTexturePathResolver.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <format>
#include <system_error>

std::filesystem::path ResolveSourceTexturePath(const std::filesystem::path& sourceDirectory, std::string_view authoredPath)
{
	const auto path = Paths::Normalize(sourceDirectory / Strings::ToWide(authoredPath));
	std::error_code fileError;
	if (!std::filesystem::is_regular_file(path, fileError))
	{
		throw Diagnostics::Error(std::format("texture file does not exist: '{}' in '{}'", authoredPath, Strings::ToNarrow(sourceDirectory.native())));
	}
	return path;
}
