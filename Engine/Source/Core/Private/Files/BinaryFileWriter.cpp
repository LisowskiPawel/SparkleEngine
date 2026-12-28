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
		if (bReplace && !directory.empty())
		{
			std::error_code error;
			std::filesystem::create_directories(directory, error);
			if (error)
			{
				ThrowOutputError(directory, "create output directory", error);
			}
		}

		auto* const pathText = path.c_str();
		const auto outputFile = _wfsopen(pathText, bReplace ? L"wbN" : L"wbxN", _SH_DENYWR);
		m_output.reset(outputFile);
		if (!m_output)
		{
			ThrowOutputError(path, "open output");
		}
	}

	BinaryFileWriter::~BinaryFileWriter() = default;

	void BinaryFileWriter::WriteBytes(const void* bytes, std::size_t byteCount)
	{
		if (!m_output)
		{
			throw Diagnostics::Error("Binary output is closed.");
		}

		if (byteCount != 0 && std::fwrite(bytes, 1, byteCount, m_output.get()) != byteCount)
		{
			ThrowOutputError(m_path, "write output");
		}
	}

	void BinaryFileWriter::Close()
	{
		if (!m_output)
		{
			return;
		}

		if (m_mode == FileWriteMode::CreateDurable)
		{
			const auto outputHandle = m_output.get();
			if (std::fflush(outputHandle) != 0)
			{
				ThrowOutputError(m_path, "commit output");
			}
			const int descriptor = _fileno(outputHandle);
			if (_commit(descriptor) != 0)
			{
				ThrowOutputError(m_path, "commit output");
			}
		}

		const auto file = m_output.release();
		if (std::fclose(file) != 0)
		{
			ThrowOutputError(m_path, "close output");
		}
	}
}
