// Writes binary output files and reports every failure with the path it concerns.

#include "Core/Public/Files/BinaryFileWriter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <cerrno>
#include <format>
#include <system_error>

#include <io.h>

namespace Files
{
	[[noreturn]] static void ThrowOutputError(const std::filesystem::path& path, std::string_view operation, const std::error_code& error = {errno, std::generic_category()})
	{
		const auto& nativePath = path.native();
		const std::string name = Strings::ToNarrow(nativePath);
		const auto reason = error.message();
		const std::string errorMessage = std::format("Could not {} '{}': {}", operation, name, reason);
		throw Diagnostics::Error(errorMessage);
	}

	BinaryFileWriter::BinaryFileWriter(const std::filesystem::path& path, FileWriteMode mode) :
		m_path(path),
		m_mode(mode)
	{
		const bool bReplace = mode == FileWriteMode::Replace;
		const std::filesystem::path directory = path.parent_path();
		const bool bCreateDirectory = bReplace && !directory.empty();
		if (bCreateDirectory)
		{
			std::error_code error;
			std::filesystem::create_directories(directory, error);
			const bool bHasError = static_cast<bool>(error);
			if (bHasError)
			{
				ThrowOutputError(directory, "create output directory", error);
			}
		}

		auto* const pathText = path.c_str();
		const auto outputFile = _wfsopen(pathText, bReplace ? L"wbN" : L"wbxN", _SH_DENYWR);
		m_output.reset(outputFile);
		const bool bHasOutput = static_cast<bool>(m_output);
		if (!bHasOutput)
		{
			ThrowOutputError(path, "open output");
		}
	}

	BinaryFileWriter::~BinaryFileWriter() = default;

	void BinaryFileWriter::WriteBytes(const void* bytes, std::size_t byteCount)
	{
		const bool bHasOutput = static_cast<bool>(m_output);
		if (!bHasOutput)
		{
			throw Diagnostics::Error("Binary output is closed.");
		}

		const bool bWriteFailed = byteCount != 0 && std::fwrite(bytes, 1, byteCount, m_output.get()) != byteCount;
		if (bWriteFailed)
		{
			ThrowOutputError(m_path, "write output");
		}
	}

	void BinaryFileWriter::Close()
	{
		const bool bHasOutput = static_cast<bool>(m_output);
		if (!bHasOutput)
		{
			return;
		}

		const bool bIsCreateDurable = m_mode == FileWriteMode::CreateDurable;
		if (bIsCreateDurable)
		{
			const auto outputHandle = m_output.get();
			const bool bFlushFailed = std::fflush(outputHandle) != 0;
			if (bFlushFailed)
			{
				ThrowOutputError(m_path, "commit output");
			}

			const int descriptor = _fileno(outputHandle);
			const bool bHasCommit = _commit(descriptor) != 0;
			if (bHasCommit)
			{
				ThrowOutputError(m_path, "commit output");
			}
		}

		const auto file = m_output.release();
		const bool bCloseFailed = std::fclose(file) != 0;
		if (bCloseFailed)
		{
			ThrowOutputError(m_path, "close output");
		}
	}
}
