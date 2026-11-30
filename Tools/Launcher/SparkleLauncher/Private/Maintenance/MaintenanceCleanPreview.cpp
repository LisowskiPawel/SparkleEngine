#include "SparkleLauncher/MaintenanceOperations.h"

#include <system_error>

namespace SparkleLauncher
{
	void InspectMaintenanceCleanTarget(MaintenanceCleanTarget& target)
	{
		target.FileCount = 0;
		target.DirectoryCount = 0;
		target.ByteCount = 0;
		std::error_code errorCode;
		target.bExists = std::filesystem::exists(target.Path, errorCode);
		if (!target.bExists || errorCode)
		{
			return;
		}

		if (std::filesystem::is_regular_file(target.Path, errorCode))
		{
			target.FileCount = 1;
			target.ByteCount = std::filesystem::file_size(target.Path, errorCode);
			if (errorCode)
			{
				target.ByteCount = 0;
			}
			return;
		}

		if (!std::filesystem::is_directory(target.Path, errorCode))
		{
			return;
		}

		std::filesystem::recursive_directory_iterator iterator(target.Path, std::filesystem::directory_options::skip_permission_denied, errorCode);
		const std::filesystem::recursive_directory_iterator end;
		while (iterator != end)
		{
			const std::filesystem::directory_entry entry = *iterator;
			if (entry.is_directory(errorCode))
			{
				++target.DirectoryCount;
			}
			else if (entry.is_regular_file(errorCode))
			{
				++target.FileCount;
				const auto byteCount = entry.file_size(errorCode);
				if (!errorCode)
				{
					target.ByteCount += byteCount;
				}
			}
			errorCode.clear();
			iterator.increment(errorCode);
			errorCode.clear();
		}
	}
}
