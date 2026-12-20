#pragma once

#include <filesystem>
#include <string_view>

namespace SparkleTools
{
	class ScratchDirectory final
	{
	public:
		explicit ScratchDirectory(const std::filesystem::path& parent, std::string_view prefix = {});
		~ScratchDirectory() noexcept;

		ScratchDirectory(const ScratchDirectory&) = delete;
		ScratchDirectory& operator=(const ScratchDirectory&) = delete;

		const std::filesystem::path& GetPath() const noexcept { return m_path; }

		void Settle(bool bChildSettled) noexcept;

	private:
		std::filesystem::path m_path;
		bool m_bCanRemove = true;
	};
}
