// Records the inputs and products of a cook so the next run can tell what is stale.

#include "Planning/CookDependencies.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/ExecutablePaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "SourceImporters/Public/Types/ImportedScene.h"

#include <nlohmann/json.hpp>
#include <algorithm>

std::int64_t CookObservationTime() noexcept
{
	return std::filesystem::file_time_type::clock::now().time_since_epoch().count();
}

std::filesystem::path CookDependencyPath(const std::filesystem::path& path)
{
	return std::filesystem::absolute(path).lexically_normal().make_preferred();
}

static CookFileState ObserveCookFile(const std::filesystem::path& path)
{
	std::error_code missing;
	const std::filesystem::directory_entry file(path, missing);
	if (!file.is_regular_file(missing))
	{
		return {};
	}
	return {.size = file.file_size(), .written = file.last_write_time().time_since_epoch().count()};
}

const CookFiles::value_type& RecordCookInput(CookFiles& files, const std::filesystem::path& source, std::int64_t observedBefore)
{
	const auto [file, bInserted] = files.try_emplace(CookDependencyPath(source));
	if (bInserted)
	{
		file->second = ObserveCookFile(file->first);
	}
	// A write time later than now belongs to an archive or another clock and says nothing about this cook.
	const auto written = file->second.written;
	if (written > observedBefore && written <= CookObservationTime())
	{
		throw Diagnostics::Error("Cook dependency changed during preparation: " + Strings::ToNarrow(file->first.wstring()));
	}
	return *file;
}

const CookFiles::value_type& RecordTextureSource(CookFiles& files, const std::filesystem::path& source, std::int64_t observedBefore)
{
	const auto& entry = RecordCookInput(files, source, observedBefore);
	if (!entry.second.written)
	{
		throw Diagnostics::Error("Texture source does not exist: " + Strings::ToNarrow(entry.first.wstring()));
	}
	return entry;
}

CookFiles ObserveSceneInputs(const ImportedScene& scene, std::int64_t observedBefore)
{
	CookFiles files;
	for (const auto& source : scene.sourceFiles)
	{
		const auto& [path, state] = RecordCookInput(files, source.path, observedBefore);
		if ((state.written != 0) != source.bAvailable)
		{
			throw Diagnostics::Error("Scene input changed during import: " + Strings::ToNarrow(path.wstring()));
		}
	}
	return files;
}

static void RecordToolBundle(CookFiles& files, const std::filesystem::path& executable, std::int64_t observedBefore)
{
	RecordCookInput(files, executable, observedBefore);
	for (const auto& item : std::filesystem::directory_iterator(executable.parent_path()))
	{
		if (Paths::GetLowercaseExtension(item.path()) == L".dll")
		{
			RecordCookInput(files, item.path(), observedBefore);
		}
	}
}

CookFiles ObserveCookTools(const std::filesystem::path& worker, std::int64_t observedBefore)
{
	CookFiles files;
	RecordToolBundle(files, Filesystem::GetExecutablePath(), observedBefore);
	if (!worker.empty())
	{
		RecordToolBundle(files, worker, observedBefore);
	}
	return files;
}

bool CookInputsCurrent(const CookFiles& inputs)
{
	return std::ranges::all_of(inputs, [](const auto& entry) { return ObserveCookFile(entry.first) == entry.second; });
}

bool CookProductCurrent(const std::filesystem::path& path, const CookDependencies& dependencies)
{
	const auto normalizedPath = Paths::Normalize(path);
	const auto expected = dependencies.products.find(normalizedPath);
	return expected != dependencies.products.end() && ObserveCookFile(expected->first) == expected->second;
}

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CookFileState, size, written)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CookDependencies, tools, inputs, textureSources, products)

std::optional<CookDependencies> ReadCookDependencies(const std::filesystem::path& path)
{
	try
	{
		const auto text = Files::ReadFileText(path);
		return nlohmann::json::parse(text).get<CookDependencies>();
	}
	catch (const std::exception&)
	{
		return std::nullopt;
	}
}

void RecordCookOutputs(CookDependencies& dependencies, const Files::StagedFileSet& files, std::size_t first, std::size_t end)
{
	for (auto index = first; index < end; ++index)
	{
		const auto& file = files.GetFile(index);
		const auto state = ObserveCookFile(file.StagedPath);
		if (!state.written)
		{
			throw Diagnostics::Error("Cook did not stage an expected output.");
		}
		dependencies.products.insert_or_assign(Paths::Normalize(file.FinalPath), state);
	}
}

void WriteCookDependencies(const std::filesystem::path& path, const CookDependencies& dependencies)
{
	Files::WriteFileTextAtomic(path, nlohmann::json(dependencies).dump());
}
