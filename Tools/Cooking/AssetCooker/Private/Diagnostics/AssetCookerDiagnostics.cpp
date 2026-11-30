#include "AssetCookerDiagnostics.h"

#include <utility>

void AssetCookerDiagnostics::AddError(std::string message, const std::filesystem::path& sourcePath)
{
	m_records.push_back({std::move(message), sourcePath.string()});
}

std::vector<AssetCookerDiagnosticRecord> AssetCookerDiagnostics::ReleaseRecords()
{
	return std::move(m_records);
}
