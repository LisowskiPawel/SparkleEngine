#pragma once

#include "Assets/Public/AssetsAPI.h"

#include "Assets/Public/Cooked/CookedAssetAllocationBudget.h"

#include <cstdint>
#include <filesystem>
#include <span>
#include <stop_token>

namespace Files
{
	class FileSetReadScope;
}

namespace Assets
{
	class SPARKLE_ASSETS_API CookedAssetFileSet final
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
			friend class CookedAssetFileSet;
			MappedFile(void* data, std::size_t size) noexcept;
			void* m_data;
			std::size_t m_size;
		};

		CookedAssetAllocationBudget& GetAllocationBudget() const noexcept { return m_budget; }

		explicit CookedAssetFileSet(const Files::FileSetReadScope& publication, CookedAssetAllocationBudget& budget, std::stop_token stop = {});

		CookedAssetFileSet(const CookedAssetFileSet&) = delete;
		CookedAssetFileSet& operator=(const CookedAssetFileSet&) = delete;

		MappedFile Map(const std::filesystem::path& path) const;

	private:
		CookedAssetAllocationBudget& m_budget;
		const Files::FileSetReadScope& m_publication;
		std::stop_token m_stop;
	};
}
