// Writes binary output files and reports every failure with the path it concerns.

#pragma once

#include "Core/Public/CoreAPI.h"

#include <cstdio>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <type_traits>
#include <vector>

namespace Files
{
	enum class FileWriteMode : std::uint8_t
	{
		Replace,
		CreateDurable
	};

	class SPARKLE_CORE_API BinaryFileWriter final
	{
	public:
		explicit BinaryFileWriter(const std::filesystem::path& path, FileWriteMode mode = FileWriteMode::Replace);
		~BinaryFileWriter();
		BinaryFileWriter(const BinaryFileWriter&) = delete;
		BinaryFileWriter& operator=(const BinaryFileWriter&) = delete;

		template <typename T> void WriteValue(const T& value)
		{
			static_assert(std::is_trivially_copyable_v<T>, "BinaryFileWriter requires trivially-copyable values");
			WriteBytes(&value, sizeof(T));
		}

		template <typename T> void WriteArray(const std::vector<T>& values)
		{
			static_assert(std::is_trivially_copyable_v<T>, "BinaryFileWriter requires trivially-copyable values");
			WriteBytes(values.data(), sizeof(T) * values.size());
		}

		void WriteBytes(const void* bytes, std::size_t byteCount);
		void Close();

	private:
		std::filesystem::path m_path;
		FileWriteMode m_mode;
		std::unique_ptr<std::FILE, decltype(&std::fclose)> m_output{nullptr, &std::fclose};
	};

	template <typename THeader, typename... TElement> void WriteBinaryFile(const std::filesystem::path& path, const THeader& header, const std::vector<TElement>&... arrays)
	{
		BinaryFileWriter output(path);
		output.WriteValue(header);
		(output.WriteArray(arrays), ...);
		output.Close();
	}
}
