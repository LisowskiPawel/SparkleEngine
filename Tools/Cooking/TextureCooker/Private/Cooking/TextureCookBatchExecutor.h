#pragma once

#include "TextureCookRequestList.h"
#include <exception>
#include "Cooking/TextureCookMemoryLimiter.h"
#include "Core/Public/Files/FileSetPublication.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

class TextureCookBatchExecutor final
{
public:
	TextureCookBatchExecutor(
	    const std::vector<TextureCookRequest>& requests,
	    std::span<const std::filesystem::path> sources,
	    std::span<const Files::FilePublication> publication,
	    std::size_t memoryBudgetBytes);
	~TextureCookBatchExecutor();

	TextureCookBatchExecutor(const TextureCookBatchExecutor&) = delete;
	TextureCookBatchExecutor& operator=(const TextureCookBatchExecutor&) = delete;

	bool Execute();

private:
	static void CookRange(std::uint32_t begin, std::uint32_t end, std::uint32_t thread, void* argument) noexcept;
	void CookRequest(std::uint32_t index);
	bool ReportFirstFailure() const;

	const std::vector<TextureCookRequest>& m_requests;
	std::span<const std::filesystem::path> m_sources;
	std::span<const Files::FilePublication> m_publication;
	const std::uint32_t m_workers;
	TextureCookMemoryLimiter m_memoryLimiter;
	TextureCookMemoryLimiter m_sourceMemoryLimiter;
	std::vector<std::exception_ptr> m_results;
};
