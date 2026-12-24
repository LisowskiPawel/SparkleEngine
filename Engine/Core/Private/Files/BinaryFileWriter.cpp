#include "Core/Public/Files/BinaryFileWriter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <cerrno>
#include <format>
#include <system_error>

#include <io.h>
#include <share.h>

namespace Files
{
	[[noreturn]] static void ThrowOutputError(const std::filesystem::path& path, std::string_view operation, int error)
	{
		const auto name = Strings::ToNarrow(path.native());
		const auto reason = std::generic_category().message(error);
		throw Diagnostics::Error(std::format("Could not {} '{}': {}", operation, name, reason));
	}

	BinaryFileWriter::BinaryFileWriter(const std::filesystem::path& path, FileWriteMode mode) :
	    m_path(path),
	    m_mode(mode)
	{
		if (path.empty())
		{
			throw Diagnostics::Error("Binary output requires a file path.");
		}
		const bool bReplace = mode == FileWriteMode::Replace;
		const auto directory = path.parent_path();
		if (bReplace && !directory.empty())
		{
			std::error_code error;
			std::filesystem::create_directories(directory, error);
			if (error)
			{
				throw Diagnostics::Error(std::format("Could not create output directory '{}': {}", Strings::ToNarrow(directory.native()), error.message()));
			}
		}
		m_output.reset(_wfsopen(path.c_str(), bReplace ? L"wbN" : L"wbxN", _SH_DENYWR));
		if (!m_output)
		{
			ThrowOutputError(path, "open output", errno);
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
			ThrowOutputError(m_path, "write output", errno);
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
			const bool bFlushed = std::fflush(m_output.get()) == 0;
			const bool bCommitted = bFlushed && _commit(_fileno(m_output.get())) == 0;
			if (!bCommitted)
			{
				ThrowOutputError(m_path, "commit output", errno);
			}
		}
		if (std::fclose(m_output.release()) != 0)
		{
			ThrowOutputError(m_path, "close output", errno);
		}
	}
}
