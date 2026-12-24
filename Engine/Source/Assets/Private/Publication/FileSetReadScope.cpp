#include "Assets/Public/Publication/FileSetPublication.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Publication/PublicationDirectory.h"

#include <format>

namespace Files
{
	struct FileSetReadScope::Implementation final
	{
		PublicationDirectory Directory;
		std::stop_token Stop;
	};

	FileSetReadScope::FileSetReadScope(const std::filesystem::path& root, std::stop_token stop) :
		m_implementation(std::make_unique<Implementation>(PublicationDirectory(root, PublicationAccess::Read), stop))
	{
	}

	FileSetReadScope::~FileSetReadScope() = default;

	bool FileSetReadScope::Contains(const std::filesystem::path& path) const
	{
		return m_implementation->Directory.Contains(path);
	}

	MappedFile FileSetReadScope::Map(const std::filesystem::path& path) const
	{
		if (m_implementation->Stop.stop_requested())
		{
			throw Diagnostics::Error("Published file read cancelled.");
		}
		if (!Contains(path))
		{
			throw Diagnostics::Error(std::format("Published file '{}' escapes its pinned publication scope.", Strings::ToNarrow(path.native())));
		}
		return MappedFile(path);
	}
}
