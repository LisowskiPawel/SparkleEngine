#include "TextureCookRequestList.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Formatting/HexFormat.h"
#include "Core/Public/Strings/StringUtils.h"
#include "TextureCookRequestCodec.h"

#include <exception>
#include <fstream>
#include <sstream>

std::filesystem::path PreparedTexturePath(const std::filesystem::path& directory, TextureAssetId assetId)
{
	return directory / (Formatting::FormatHexUInt64(assetId) + ".stex");
}

void WriteTextureCookRequestList(const std::filesystem::path& outputPath, std::span<const TextureCookRequest> requests)
{
	if (outputPath.empty())
	{
		throw Diagnostics::Error("Texture cook request output path is empty.");
	}

	std::ostringstream output;
	output << TextureCookRequestCodec::Header << '\n';
	for (const TextureCookRequest& request : requests)
	{
		output << TextureCookRequestCodec::FormatLine(request) << '\n';
	}

	std::string fileError;
	if (!Files::TryWriteAllTextAtomic(outputPath, output.str(), fileError))
	{
		throw Diagnostics::Error(fileError);
	}
}

std::vector<TextureCookRequest> LoadTextureCookRequestList(const std::filesystem::path& inputPath)
{
	const std::string file = "Texture request file '" + Strings::ToNarrow(inputPath.wstring()) + "'";
	std::ifstream input(inputPath);
	if (!input.is_open())
	{
		throw Diagnostics::Error(file + " could not be opened.");
	}

	TextureCookRequestSet requestSet;
	bool bFoundHeader = false;
	std::size_t lineNumber = 0;
	for (std::string line; std::getline(input, line);)
	{
		++lineNumber;
		const auto trimmedLine = Strings::TrimAsciiWhitespace(line);
		if (trimmedLine.empty())
		{
			continue;
		}
		if (!bFoundHeader)
		{
			if (trimmedLine != TextureCookRequestCodec::Header)
			{
				throw Diagnostics::Error(file + " has an invalid header.");
			}
			bFoundHeader = true;
			continue;
		}

		try
		{
			requestSet.Add(TextureCookRequestCodec::ParseLine(trimmedLine));
		}
		catch (const std::exception& error)
		{
			throw Diagnostics::Error(file + ", line " + std::to_string(lineNumber) + ": " + error.what());
		}
	}

	if (input.bad() || !input.eof())
	{
		throw Diagnostics::Error(file + " could not be read.");
	}
	if (!bFoundHeader)
	{
		throw Diagnostics::Error(file + " is empty.");
	}
	return requestSet.ReleaseRequests();
}
