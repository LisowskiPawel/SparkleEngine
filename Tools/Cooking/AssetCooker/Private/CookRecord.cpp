// Remembers the files a cooked item was made from and produced, so the next run can tell whether it is stale.

#include "CookRecord.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/ExecutablePaths.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <nlohmann/json.hpp>

#include <algorithm>

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CookFileState, size, written)

static std::int64_t ReadClock() noexcept
{
	auto resolvedClock = std::filesystem::file_time_type::clock::now().time_since_epoch().count();
	return resolvedClock;
}

static const std::int64_t RunStart = ReadClock();

static CookFileState ObserveFile(const std::filesystem::path& path)
{
	std::error_code missing;
	const std::filesystem::directory_entry file(path, missing);
	const bool bIsRegularFile = file.is_regular_file(missing);
	if (!bIsRegularFile)
	{
		return {};
	}

	CookFileState observeFile = {.size = file.file_size(), .written = file.last_write_time().time_since_epoch().count()};
	return observeFile;
}

CookRecord StartCookRecord()
{
	const std::filesystem::path executable = Filesystem::GetExecutablePath();
	CookRecord record;
	RecordCookSource(record, executable);

	for (const std::filesystem::directory_entry& item : std::filesystem::directory_iterator(executable.parent_path()))
	{
		const auto filePath = item.path();
		const bool bGetLowercaseExtensionMatches = Paths::GetLowercaseExtension(filePath) == L".dll";
		if (bGetLowercaseExtensionMatches)
		{
			const auto sourcePath = item.path();
			RecordCookSource(record, sourcePath);
		}
	}

	return record;
}

void RecordCookSource(CookRecord& record, const std::filesystem::path& source)
{
	const CookFileState state = ObserveFile(source);
	const bool bStateMatches = state == CookFileState{};
	if (bStateMatches)
	{
		const auto& nativeSource = source.native();
		throw Diagnostics::Error("Source file is missing: " + Strings::ToNarrow(nativeSource));
	}

	// A write time later than now belongs to an archive or another clock and says nothing about this cook.
	const bool bWithinRun = state.written > RunStart && state.written <= ReadClock();
	if (bWithinRun)
	{
		const auto& nativeSource = source.native();
		throw Diagnostics::Error("File changed while it was cooked: " + Strings::ToNarrow(nativeSource));
	}

	const std::filesystem::path path = Paths::Normalize(source);
	record.insert_or_assign(path, state);
}

void RecordCookProduct(CookRecord& record, const SparkleTools::StagedFile& product)
{
	const CookFileState state = ObserveFile(product.StagedPath);
	const std::filesystem::path path = Paths::Normalize(product.FinalPath);
	record.insert_or_assign(path, state);
}

void WriteCookRecord(const std::filesystem::path& recordPath, const CookRecord& record)
{
	const std::string text = nlohmann::json(record).dump();
	Files::WriteFileTextAtomic(recordPath, text);
}

bool IsCookCurrent(const std::filesystem::path& recordPath, const CookRecord& inputs)
{
	try
	{
		const std::string text = Files::ReadFileText(recordPath);
		const auto record = nlohmann::json::parse(text).get<CookRecord>();

		// New levels have no entry in the previous texture record.
		const bool bAllMatch = std::ranges::all_of(
			inputs,
			[&record](const auto& file)
			{
				const bool bContainsEntry = record.contains(file.first);
				return bContainsEntry;
			});
		if (!bAllMatch)
		{
			return false;
		}

		const bool bCookCurrent = std::ranges::all_of(
			record,
			[](const CookRecord::value_type& file)
			{
				const bool bMatches = ObserveFile(file.first) == file.second;
				return bMatches;
			});
		return bCookCurrent;
	}
	catch (const std::exception&)
	{
		// An item without a readable record has never been cooked.
		return false;
	}
}
