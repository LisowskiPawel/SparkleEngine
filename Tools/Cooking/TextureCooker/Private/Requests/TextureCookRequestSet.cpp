#include "TextureCookRequestList.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Formatting/HexFormat.h"

#include <utility>

void TextureCookRequestSet::Add(const TextureCookRequest& request)
{
	if (request.assetId == InvalidTextureAssetId)
	{
		throw Diagnostics::Error("Texture cook request has an invalid asset id.");
	}
	if (request.sourcePath.empty())
	{
		throw Diagnostics::Error("Texture cook request has no source path.");
	}
	if (request.outputPath.empty())
	{
		throw Diagnostics::Error("Texture cook request has no output path.");
	}

	const auto [position, bInserted] = m_requests.try_emplace(request.assetId, request);
	if (!bInserted && position->second != request)
	{
		throw Diagnostics::Error("Texture cook request conflict for asset id '" + Formatting::FormatHexUInt64(request.assetId) + "'.");
	}
}

std::vector<TextureCookRequest> TextureCookRequestSet::ReleaseRequests()
{
	std::vector<TextureCookRequest> requests;
	requests.reserve(m_requests.size());
	for (auto& entry : m_requests)
	{
		requests.push_back(std::move(entry.second));
	}
	m_requests.clear();
	return requests;
}
