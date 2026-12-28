// Remembers the files a cooked item was made from and produced, so the next run can tell whether it is stale.

#pragma once

#include "CookExecution/Public/StagedFileSet.h"

#include <cstdint>
#include <filesystem>
#include <map>

// A missing file has no write time.
struct CookFileState final
{
	std::uintmax_t size = 0;
	std::int64_t written = 0;

	bool operator==(const CookFileState&) const = default;
};

using CookRecord = std::map<std::filesystem::path, CookFileState>;

// The files of the running tool belong to every record: a rebuilt tool can cook the same source differently.
CookRecord StartCookRecord();

// Fails when the source is missing, or was written after this run started: the cook may have read either version.
void RecordCookSource(CookRecord& record, const std::filesystem::path& source);

// Reads the staged file and remembers it as the output it becomes.
void RecordCookProduct(CookRecord& record, const SparkleTools::StagedFile& product);

void WriteCookRecord(const std::filesystem::path& recordPath, const CookRecord& record);

// True when the record includes the requested inputs and none of its files changed.
bool IsCookCurrent(const std::filesystem::path& recordPath, const CookRecord& inputs = {});
