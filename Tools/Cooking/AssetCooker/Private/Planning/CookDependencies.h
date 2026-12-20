#pragma once

#include "Assets/Public/Publication/FileSetPublication.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <span>

struct CookFileState final
{
	std::array<unsigned char, 16> id{};
	std::uint64_t volume = 0;
	std::uint64_t size = 0;
	std::uint64_t written = 0;
	std::uint64_t changed = 0;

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
	std::uint64_t acceptedAt = 0;
};

std::uint64_t CookObservationTime() noexcept;
std::filesystem::path CookDependencyPath(const std::filesystem::path& path);
CookFileState ObserveCookFile(const std::filesystem::path& path);
const CookFiles::value_type& RecordCookInput(CookFiles& files, const std::filesystem::path& source, std::uint64_t observedBefore);
const CookFiles::value_type& RecordTextureSource(CookFiles& files, const std::filesystem::path& source, std::uint64_t observedBefore);
CookFiles ObserveCookFiles(std::span<const std::filesystem::path> paths, std::uint64_t observedBefore);
CookFiles ObserveSceneInputs(const ImportedScene& scene, std::uint64_t observedBefore);
CookFiles ObserveCookTools(const std::filesystem::path& worker, std::uint64_t observedBefore);
bool CookInputsCurrent(const CookFiles& inputs);
bool CookProductCurrent(const std::filesystem::path& path, const CookDependencies& dependencies);
std::optional<CookDependencies> ReadCookDependencies(const std::filesystem::path& path);
void RecordCookOutputs(CookDependencies& dependencies, std::span<const Files::FilePublication> files);
void WriteCookDependencies(const std::filesystem::path& path, const CookDependencies& dependencies);
