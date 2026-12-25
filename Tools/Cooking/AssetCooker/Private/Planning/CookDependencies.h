// Records the inputs and products of a cook so the next run can tell what is stale.

#pragma once

#include "Core/Public/Files/StagedFileSet.h"

#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>

// A missing file has no write time.
struct CookFileState final
{
	std::uintmax_t size = 0;
	std::int64_t written = 0;

	bool operator==(const CookFileState&) const = default;
};

using CookFiles = std::map<std::filesystem::path, CookFileState>;

struct ImportedScene;

struct CookDependencies final
{
	CookFiles tools;
	CookFiles inputs;
	CookFiles textureSources;
	CookFiles products;
};

std::int64_t CookObservationTime() noexcept;
std::filesystem::path CookDependencyPath(const std::filesystem::path& path);
const CookFiles::value_type& RecordCookInput(CookFiles& files, const std::filesystem::path& source, std::int64_t observedBefore);
const CookFiles::value_type& RecordTextureSource(CookFiles& files, const std::filesystem::path& source, std::int64_t observedBefore);
CookFiles ObserveSceneInputs(const ImportedScene& scene, std::int64_t observedBefore);
CookFiles ObserveCookTools(const std::filesystem::path& worker, std::int64_t observedBefore);
bool CookInputsCurrent(const CookFiles& inputs);
bool CookProductCurrent(const std::filesystem::path& path, const CookDependencies& dependencies);
std::optional<CookDependencies> ReadCookDependencies(const std::filesystem::path& path);
void RecordCookOutputs(CookDependencies& dependencies, const Files::StagedFileSet& files, std::size_t first, std::size_t end);
void WriteCookDependencies(const std::filesystem::path& path, const CookDependencies& dependencies);
