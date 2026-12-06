#pragma once

#include "Core/Public/CoreAPI.h"

#include <memory>
#include <string>

namespace Files
{
	inline constexpr char FileSetCommitVariable[] = "SPARKLE_FILE_SET_COMMIT";

	// One launcher request and one writer arbitrate cancellation and acceptance.
	class SPARKLE_CORE_API FileSetCommit final
	{
	public:
		FileSetCommit();
		~FileSetCommit();

		FileSetCommit(const FileSetCommit&) = delete;
		FileSetCommit& operator=(const FileSetCommit&) = delete;

		static std::unique_ptr<FileSetCommit> OpenFromEnvironment();

		const std::string& Name() const noexcept { return m_name; }

		// True authorizes process termination before the writer starts replacing files.
		bool RequestStop() noexcept;
		bool Begin() noexcept;
		bool Accept() noexcept;
		bool IsCanceled() const noexcept;

	private:
		explicit FileSetCommit(std::string name);

		struct Mapping;
		std::string m_name;
		std::unique_ptr<Mapping> m_mapping;
	};
}
