// Hands the Ozz archives stored inside skeleton and animation assets to the animation runtime.

#include "Animation/OzzArchive.h"

#include "Core/Public/Diagnostics/Error.h"

void FillOzzStream(ozz::io::MemoryStream& stream, std::span<const std::uint8_t> archive)
{
	auto* const archiveData = archive.data();
	const auto archiveSize = archive.size();
	const bool bWriteFailed = stream.Write(archiveData, archiveSize) != archive.size() || stream.Seek(0, ozz::io::Stream::kSet) != 0;
	if (bWriteFailed)
	{
		throw Diagnostics::Error("Cooked Ozz archive is too large for the animation runtime.");
	}
}
