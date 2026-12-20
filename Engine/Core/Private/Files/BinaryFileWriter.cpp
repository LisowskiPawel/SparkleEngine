#include "PCH.h"

#include "Core/Public/Files/BinaryFileWriter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"

#include <limits>

Files::BinaryFileWriter::BinaryFileWriter(const std::filesystem::path& path) :
	m_path(path),
	m_output(OpenBinaryOutput(m_path))
{
}

Files::BinaryFileWriter::~BinaryFileWriter() = default;

void Files::BinaryFileWriter::WriteBytes(const void* bytes, std::size_t byteCount)
{
	if (byteCount > static_cast<std::size_t>((std::numeric_limits<std::streamsize>::max)()))
	{
		throw Diagnostics::Error("Binary payload exceeds the output stream size limit.");
	}
	if (byteCount == 0)
	{
		return;
	}

	m_output.write(reinterpret_cast<const char*>(bytes), static_cast<std::streamsize>(byteCount));
	if (!m_output.good())
	{
		throw Diagnostics::Error("Failed to write binary output.");
	}
}

void Files::BinaryFileWriter::Close()
{
	CloseBinaryOutput(m_output, m_path);
}
