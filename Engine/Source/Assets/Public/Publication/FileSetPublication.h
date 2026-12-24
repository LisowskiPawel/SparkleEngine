#pragma once

#include "Assets/Public/AssetsAPI.h"
#include "Core/Public/Files/MappedFile.h"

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
		FilePublication ReservePreparedFile(const FilePublication& file);
		std::size_t GetStagedFileCount() const noexcept;
		// Staging order is stable. Borrowed paths must be consumed before another reservation or Publish.
		const FilePublication& GetStagedFile(std::size_t index) const;
		void Publish();

	private:
		struct Implementation;
		std::unique_ptr<Implementation> m_implementation;
	};
}
