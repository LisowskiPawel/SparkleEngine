#include "PCH.h"

#include "Cooking/TextureCookBatchExecutor.h"

#include "Cooking/TextureAssetCooker.h"
#include "CookTaskRange.h"
#include "SourceLoading/TextureSource.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "ToolConsole.h"
#include "ToolWorkProgressWriter.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <string>
#include <vector>

TextureCookBatchExecutor::TextureCookBatchExecutor(
    const std::vector<TextureCookRequest>& requests,
    std::span<const std::filesystem::path> sources,
    std::span<const Files::FilePublication> publication,
    std::size_t memoryBudgetBytes,
    ToolWorkProgressWriter& progress) :
    m_requests(requests),
    m_sources(sources),
    m_publication(publication),
    m_workers(Cooking::CookWorkerCount()),
    m_memoryLimiter(memoryBudgetBytes),
    m_sourceMemoryLimiter(2 * MaximumTextureSourceBytes * m_workers),
    m_progress(progress)
{
}

TextureCookBatchExecutor::~TextureCookBatchExecutor()
{
	for (const Files::FilePublication& file : m_publication)
	{
		Files::CleanupTemporaryFile(file.StagedPath);
	}
}

bool TextureCookBatchExecutor::Execute()
{
	m_results.assign(m_requests.size(), {});
	m_completedRequests.store(0);
	Cooking::RunCookRange(m_requests.size(), m_workers, CookRange, this);
	return !ReportFirstFailure();
}

bool TextureCookBatchExecutor::ReportFirstFailure() const
{
	for (std::size_t index = 0; index < m_results.size(); ++index)
	{
		const auto& failure = m_results[index];
		if (!failure)
		{
			continue;
		}

		std::string reason;
		try
		{
			std::rethrow_exception(failure);
		}
		catch (const std::exception& error)
		{
			reason = error.what();
		}
		catch (...)
		{
			reason = "Unknown texture cook failure.";
		}
		ToolConsole::Error(std::format("{}: {}", Strings::ToNarrow(m_requests[index].sourcePath.wstring()), reason));
		return true;
	}
	return false;
}

void TextureCookBatchExecutor::CookRange(std::uint32_t begin, std::uint32_t end, std::uint32_t, void* argument) noexcept
{
	auto& batch = *static_cast<TextureCookBatchExecutor*>(argument);
	for (auto index = begin; index < end; ++index)
	{
		try
		{
			batch.CookRequest(index);
		}
		catch (...)
		{
			batch.m_results[index] = std::current_exception();
		}
	}
}

void TextureCookBatchExecutor::CookRequest(std::uint32_t index)
{
	const auto& request = m_requests[index];
	const auto& stagedPath = m_publication[index].StagedPath;
	Files::CleanupTemporaryFile(stagedPath);

	CookTextureAsset(request, m_sources[index], stagedPath, m_memoryLimiter, m_sourceMemoryLimiter);
	const std::size_t completed = ++m_completedRequests;
	const auto sourceName = Strings::ToNarrow(request.sourcePath.filename().wstring());
	m_progress.Report("Cooked texture", sourceName, completed, m_requests.size() + 1);
}
