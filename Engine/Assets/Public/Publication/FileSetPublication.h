#pragma once

#include "Assets/Public/AssetsAPI.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <stop_token>

namespace Files
{
	struct FilePublication final
	{
		std::filesystem::path StagedPath;
		std::filesystem::path PublishedPath;
	};

	class SPARKLE_ASSETS_API FileSetReadScope final
	{
	public:
		class SPARKLE_ASSETS_API MappedFile final
		{
		public:
			~MappedFile() noexcept;
			MappedFile(const MappedFile&) = delete;
			MappedFile& operator=(const MappedFile&) = delete;

			std::span<const std::uint8_t> GetBytes() const noexcept { return {static_cast<const std::uint8_t*>(m_data), m_size}; }

		private:
			friend class FileSetReadScope;
			MappedFile(void* data, std::size_t size) noexcept;
			void* m_data;
			std::size_t m_size;
		};

		explicit FileSetReadScope(const std::filesystem::path& root, std::stop_token stop = {});
		~FileSetReadScope();

		FileSetReadScope(const FileSetReadScope&) = delete;
		FileSetReadScope& operator=(const FileSetReadScope&) = delete;

		bool Contains(const std::filesystem::path& path) const;
		MappedFile Map(const std::filesystem::path& path) const;

	private:
		struct Implementation;
		std::unique_ptr<Implementation> m_implementation;
	};

	class SPARKLE_ASSETS_API FileSetPublisher final
	{
	public:
		// Acquire before staging. Interrupted output requires clean/regenerate; no journal replay.
		explicit FileSetPublisher(std::span<const std::filesystem::path> roots, std::span<const std::filesystem::path> protectedInputs = {});
		~FileSetPublisher();

		FileSetPublisher(const FileSetPublisher&) = delete;
		FileSetPublisher& operator=(const FileSetPublisher&) = delete;

		FilePublication StageFile(const std::filesystem::path& output);
		// Reserve paths before dispatch. The producer owns its staged files until it settles.
		void ReservePreparedFiles(std::span<const FilePublication> files);
		void Publish();

	private:
		struct Implementation;
		std::unique_ptr<Implementation> m_implementation;
	};
}
