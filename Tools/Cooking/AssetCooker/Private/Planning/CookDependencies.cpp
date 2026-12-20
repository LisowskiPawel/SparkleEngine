#include "CookDependencies.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Json/JsonInputAdmission.h"
#include "Core/Public/Paths/ExecutablePaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Types/ImportedScene.h"

#include <nlohmann/json.hpp>
#include <Windows.h>
#include <algorithm>
#include <string>
#include <vector>

std::uint64_t CookObservationTime() noexcept
{
	FILETIME time{};
	GetSystemTimePreciseAsFileTime(&time);
	return (static_cast<std::uint64_t>(time.dwHighDateTime) << 32u) | time.dwLowDateTime;
}

std::filesystem::path CookDependencyPath(const std::filesystem::path& path)
{
	return std::filesystem::absolute(path).lexically_normal().make_preferred();
}

CookFileState ObserveCookFile(const std::filesystem::path& path)
{
	const HANDLE file = CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
	if (file == INVALID_HANDLE_VALUE)
	{
		const DWORD error = GetLastError();
		if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND)
		{
			return {};
		}
		throw Diagnostics::Error("Could not inspect cook dependency '" + Strings::ToNarrow(path.wstring()) + "'.");
	}

	FILE_ID_INFO id{};
	FILE_BASIC_INFO basic{};
	FILE_STANDARD_INFO standard{};
	const bool bReadIdentity = GetFileInformationByHandleEx(file, FileIdInfo, &id, sizeof(id)) && GetFileInformationByHandleEx(file, FileBasicInfo, &basic, sizeof(basic));
	const bool bRead = bReadIdentity && GetFileInformationByHandleEx(file, FileStandardInfo, &standard, sizeof(standard));
	CloseHandle(file);
	if (bRead && standard.Directory)
	{
		return {};
	}
	if (!bRead || basic.ChangeTime.QuadPart <= 0)
	{
		throw Diagnostics::Error("Could not identify cook dependency '" + Strings::ToNarrow(path.wstring()) + "'.");
	}
	CookFileState state;
	std::ranges::copy(id.FileId.Identifier, state.id.begin());
	state.volume = id.VolumeSerialNumber;
	state.size = standard.EndOfFile.QuadPart;
	state.written = basic.LastWriteTime.QuadPart;
	state.changed = basic.ChangeTime.QuadPart;
	return state;
}

const CookFiles::value_type& RecordCookInput(CookFiles& files, const std::filesystem::path& source, std::uint64_t observedBefore)
{
	const auto [file, bInserted] = files.try_emplace(CookDependencyPath(source));
	if (bInserted)
	{
		file->second = ObserveCookFile(file->first);
	}
	if (file->second.changed > observedBefore)
	{
		throw Diagnostics::Error("Cook dependency changed during preparation: " + Strings::ToNarrow(file->first.wstring()));
	}
	return *file;
}

const CookFiles::value_type& RecordTextureSource(CookFiles& files, const std::filesystem::path& source, std::uint64_t observedBefore)
{
	const auto& entry = RecordCookInput(files, source, observedBefore);
	if (!entry.second.changed)
	{
		throw Diagnostics::Error("Texture source does not exist: " + Strings::ToNarrow(entry.first.wstring()));
	}
	return entry;
}

CookFiles ObserveCookFiles(std::span<const std::filesystem::path> paths, std::uint64_t observedBefore)
{
	CookFiles files;
	for (const auto& source : paths)
	{
		RecordCookInput(files, source, observedBefore);
	}
	return files;
}

CookFiles ObserveSceneInputs(const ImportedScene& scene, std::uint64_t observedBefore)
{
	CookFiles files;
	for (const auto& source : scene.sourceFiles)
	{
		const auto& [path, state] = RecordCookInput(files, source.path, observedBefore);
		if ((state.changed != 0) != source.bAvailable)
		{
			throw Diagnostics::Error("Scene input changed during import: " + Strings::ToNarrow(path.wstring()));
		}
	}
	return files;
}

static void AppendToolBundle(const std::filesystem::path& executable, std::vector<std::filesystem::path>& files)
{
	files.push_back(executable);
	for (const auto& item : std::filesystem::directory_iterator(executable.parent_path()))
	{
		if (Paths::GetLowercaseExtension(item.path()) == L".dll")
		{
			files.push_back(item.path());
		}
	}
}

CookFiles ObserveCookTools(const std::filesystem::path& worker, std::uint64_t observedBefore)
{
	std::vector<std::filesystem::path> files;
	AppendToolBundle(Filesystem::GetExecutablePath(), files);
	if (!worker.empty())
	{
		AppendToolBundle(worker, files);
	}
	return ObserveCookFiles(files, observedBefore);
}

bool CookInputsCurrent(const CookFiles& inputs)
{
	return std::ranges::all_of(inputs, [](const auto& entry) { return ObserveCookFile(entry.first) == entry.second; });
}

bool CookProductCurrent(const std::filesystem::path& path, const CookDependencies& dependencies)
{
	const auto normalized = Paths::Normalize(path);
	const auto expected = dependencies.products.find(normalized);
	if (expected == dependencies.products.end())
	{
		return false;
	}
	auto installed = ObserveCookFile(normalized);
	if (installed.changed == 0 || installed.changed > dependencies.acceptedAt)
	{
		return false;
	}
	// A staged file keeps its ID and write time when the publisher moves it into place.
	installed.changed = expected->second.changed;
	return installed == expected->second;
}

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CookFileState, id, volume, size, written, changed)

static nlohmann::json EncodeFiles(const CookFiles& files)
{
	auto result = nlohmann::json::object();
	for (const auto& [path, state] : files)
	{
		result[Strings::ToNarrow(path.wstring())] = state;
	}
	return result;
}

static CookFiles DecodeFiles(const nlohmann::json& object)
{
	if (!object.is_object())
	{
		throw Diagnostics::Error("Expected cook dependency paths.");
	}
	CookFiles files;
	for (const auto& entry : object.items())
	{
		const auto path = std::filesystem::path(Strings::ToWide(entry.key()));
		if (!path.is_absolute())
		{
			throw Diagnostics::Error("Cook dependency paths must be absolute.");
		}
		files.emplace(path, entry.value().get<CookFileState>());
	}
	return files;
}

std::optional<CookDependencies> ReadCookDependencies(const std::filesystem::path& path)
{
	try
	{
		const auto accepted = ObserveCookFile(path);
		std::string contents;
		std::string error;
		constexpr std::size_t maximumBytes = 32u * 1024u * 1024u;
		const bool bReadAcceptedFile = accepted.changed && Files::TryReadAllText(path, contents, error, maximumBytes);
		const bool bUnchangedDuringRead = bReadAcceptedFile && ObserveCookFile(path) == accepted;
		if (!bUnchangedDuringRead)
		{
			return std::nullopt;
		}
		const Json::InputAdmission admission(contents, maximumBytes);
		const auto data = nlohmann::json::parse(contents);
		return CookDependencies{
		    .tools = DecodeFiles(data.at("tools")),
		    .inputs = DecodeFiles(data.at("inputs")),
		    .textureSources = DecodeFiles(data.at("textureSources")),
		    .products = DecodeFiles(data.at("products")),
		    .acceptedAt = accepted.changed};
	}
	catch (const std::exception&)
	{
		return std::nullopt;
	}
}

void RecordCookOutputs(CookDependencies& dependencies, std::span<const Files::FilePublication> files)
{
	for (const auto& file : files)
	{
		const auto state = ObserveCookFile(file.StagedPath);
		if (!state.changed)
		{
			throw Diagnostics::Error("Cook did not stage an expected output.");
		}
		dependencies.products.insert_or_assign(Paths::Normalize(file.PublishedPath), state);
	}
}

void WriteCookDependencies(const std::filesystem::path& path, const CookDependencies& dependencies)
{
	const nlohmann::json data = {
	    {"tools", EncodeFiles(dependencies.tools)},
	    {"inputs", EncodeFiles(dependencies.inputs)},
	    {"textureSources", EncodeFiles(dependencies.textureSources)},
	    {"products", EncodeFiles(dependencies.products)}};
	std::string error;
	if (!Files::TryWriteAllTextAtomic(path, data.dump(), error))
	{
		throw Diagnostics::Error(error);
	}
}
