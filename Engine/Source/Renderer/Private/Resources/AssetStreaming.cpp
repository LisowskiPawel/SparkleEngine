// Brings requested assets onto the GPU without stalling the frame: prepared on worker lanes, then uploaded and kept resident within budget.

#include "PCH.h"
#include "Resources/AssetStreaming.h"

#include "Platform/Public/Threading/TaskLanes.h"
#include "RHI/Public/Commands/RhiCommandListExecutor.h"

#include <algorithm>
#include <format>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_assetStreamingLogger, "Renderer.AssetStreaming");

StreamedAsset::StreamedAsset(std::uint64_t reservedBytes) noexcept :
	m_reservedBytes(reservedBytes)
{
}

void StreamedAsset::RunStep(void (StreamedAsset::*step)()) noexcept
{
	if (m_bCancelled || m_failure)
	{
		return;
	}

	try
	{
		(this->*step)();
	}
	catch (...)
	{
		m_failure = std::current_exception();
	}
}

bool StreamedAsset::IsPreparationSettled() const noexcept
{
	// The read starts the preparation before it completes, so the order of these two checks matters.
	const bool bReadSettled = !m_read || m_read->IsComplete();
	return bReadSettled && m_preparation->IsComplete();
}

[[noreturn]] static void ReportFailedPreparation(const std::string& description, std::exception_ptr failure) noexcept
{
	try
	{
		std::rethrow_exception(failure);
	}
	catch (const std::exception& error)
	{
		const char* reason = error.what();
		const std::string message = std::format("{} failed to load: {}", description, reason);
		Diagnostics::Fatal(g_assetStreamingLogger, __FILE__, __LINE__, message);
	}
	catch (...)
	{
		const std::string message = std::format("{} failed to load.", description);
		Diagnostics::Fatal(g_assetStreamingLogger, __FILE__, __LINE__, message);
	}
}

AssetStreaming::AssetStreaming(const TaskLanes& tasks, const RhiCommandListExecutor& commandListExecutor, const AssetStreamingBudget& budget) noexcept :
	m_tasks(tasks),
	m_commandListExecutor(commandListExecutor),
	m_budget(budget)
{
}

AssetStreaming::~AssetStreaming() noexcept
{
	CancelAll();
	// A worker uses its asset until its task completes, so every task settles before the first asset is destroyed.
	for (const std::unique_ptr<StreamedAsset>& asset : m_assets)
	{
		if (asset->m_read)
		{
			asset->m_read->Wait();
		}
		if (asset->m_preparation)
		{
			asset->m_preparation->Wait();
		}
	}
}

StreamedAsset& AssetStreaming::Admit(std::unique_ptr<StreamedAsset> asset)
{
	if (asset->m_reservedBytes > m_budget.MaximumPreparedBytes)
	{
		const auto description = asset->Describe();
		const std::string message = std::format("{} exceeds the memory budget for prepared assets.", description);
		Diagnostics::Fatal(g_assetStreamingLogger, __FILE__, __LINE__, message);
	}
	return *m_assets.emplace_back(std::move(asset));
}

void AssetStreaming::CancelAll() noexcept
{
	for (const std::unique_ptr<StreamedAsset>& asset : m_assets)
	{
		asset->Cancel();
	}
}

void AssetStreaming::AdvancePreparations()
{
	FinishPreparations();
	RequireResidentCapacity();
	StartPreparations();
}

void AssetStreaming::FinishPreparations() noexcept
{
	for (const std::unique_ptr<StreamedAsset>& asset : m_assets)
	{
		if (asset->m_stage != Stage::Preparing || !asset->IsPreparationSettled())
		{
			continue;
		}
		asset->m_stage = Stage::Prepared;
		if (asset->m_bCancelled)
		{
			continue;
		}
		if (asset->m_failure)
		{
			const auto description = asset->Describe();
			ReportFailedPreparation(description, asset->m_failure);
		}
		asset->m_uploadBytes = asset->GetUploadBytes();
		if (asset->m_uploadBytes > m_budget.MaximumPendingUploadBytes)
		{
			const auto description = asset->Describe();
			const std::string message = std::format("{} exceeds the budget for pending uploads.", description);
			Diagnostics::Fatal(g_assetStreamingLogger, __FILE__, __LINE__, message);
		}
	}

	std::erase_if(
		m_assets,
		[](const std::unique_ptr<StreamedAsset>& asset) noexcept
		{
			const bool bUnused = asset->m_stage == Stage::Queued || asset->m_stage == Stage::Prepared;
			return asset->m_bCancelled && bUnused;
		});
}

// Without this check an asset that can never fit would wait for its upload forever and stay missing without a word.
void AssetStreaming::RequireResidentCapacity() const noexcept
{
	std::uint64_t requiredBytes = m_residentBytes;
	for (const Retirement& retirement : m_retirements)
	{
		requiredBytes -= retirement.Bytes;
	}
	for (const std::unique_ptr<StreamedAsset>& asset : m_assets)
	{
		if (asset->m_stage == Stage::Uploading && asset->m_bCancelled)
		{
			requiredBytes -= asset->m_uploadBytes;
		}
	}

	for (const std::unique_ptr<StreamedAsset>& asset : m_assets)
	{
		if (asset->m_stage != Stage::Prepared)
		{
			continue;
		}
		requiredBytes += asset->m_uploadBytes;
		if (requiredBytes > m_budget.MaximumResidentBytes)
		{
			const auto description = asset->Describe();
			const std::string message = std::format(
				"{} does not fit on the GPU: with it the scene needs {} bytes of this kind of asset, exceeding their {}-byte budget. Reduce the size of the scene's assets.",
				description,
				requiredBytes,
				m_budget.MaximumResidentBytes);
			Diagnostics::Fatal(g_assetStreamingLogger, __FILE__, __LINE__, message);
		}
	}
}

void AssetStreaming::StartPreparations()
{
	// An asset's prepared memory stays in use until the GPU has read its upload.
	std::uint64_t preparedBytes = 0;
	std::uint32_t runningCount = 0;
	for (const std::unique_ptr<StreamedAsset>& asset : m_assets)
	{
		if (asset->m_stage != Stage::Queued)
		{
			preparedBytes += asset->m_reservedBytes;
		}
		if (asset->m_stage == Stage::Preparing)
		{
			++runningCount;
		}
	}

	for (const std::unique_ptr<StreamedAsset>& asset : m_assets)
	{
		if (runningCount == m_budget.MaximumConcurrentPreparations)
		{
			return;
		}
		const bool bFits = asset->m_reservedBytes <= m_budget.MaximumPreparedBytes - preparedBytes;
		if (asset->m_stage == Stage::Queued && bFits)
		{
			StartPreparation(*asset);
			preparedBytes += asset->m_reservedBytes;
			++runningCount;
		}
	}
}

void AssetStreaming::StartPreparation(StreamedAsset& asset)
{
	asset.m_stage = Stage::Preparing;
	const std::uint32_t workerIndex = m_startedPreparationCount++;
	auto* const background = m_tasks.GetBackground();
	asset.m_preparation.emplace(background, [&asset] { asset.RunStep(&StreamedAsset::Prepare); });
	if (!asset.HasSourceFile())
	{
		asset.m_preparation->Start(workerIndex);
		return;
	}

	auto* const blockingIo = m_tasks.GetBlockingIo();
	asset.m_read.emplace(
		blockingIo,
		[&asset, workerIndex]
		{
			asset.RunStep(&StreamedAsset::ReadSource);
			asset.m_preparation->Start(workerIndex);
		});
	asset.m_read->Start(workerIndex);
}

bool AssetStreaming::HasPreparedAssets() const noexcept
{
	return std::ranges::any_of(m_assets, [](const std::unique_ptr<StreamedAsset>& asset) noexcept { return asset->m_stage == Stage::Prepared; });
}

void AssetStreaming::UploadPrepared(RhiCommandList& commandList)
{
	std::uint64_t pendingBytes = 0;
	for (const std::unique_ptr<StreamedAsset>& asset : m_assets)
	{
		if (asset->m_stage == Stage::Uploading)
		{
			pendingBytes += asset->m_uploadBytes;
		}
	}

	for (const std::unique_ptr<StreamedAsset>& asset : m_assets)
	{
		const bool bFitsPending = asset->m_uploadBytes <= m_budget.MaximumPendingUploadBytes - pendingBytes;
		const bool bFitsResident = asset->m_uploadBytes <= m_budget.MaximumResidentBytes - m_residentBytes;
		const bool bFits = bFitsPending && bFitsResident;
		if (asset->m_stage == Stage::Prepared && bFits)
		{
			asset->Upload(commandList);
			asset->m_stage = Stage::Uploading;
			pendingBytes += asset->m_uploadBytes;
			m_residentBytes += asset->m_uploadBytes;
		}
	}
}

void AssetStreaming::RecordUploadSubmission(RhiSubmissionToken token) noexcept
{
	for (const std::unique_ptr<StreamedAsset>& asset : m_assets)
	{
		if (asset->m_stage != Stage::Uploading || asset->m_uploadSubmission)
		{
			continue;
		}
		if (!token)
		{
			const auto description = asset->Describe();
			const std::string message = std::format("The upload of {} was submitted without a completion token.", description);
			Diagnostics::Fatal(g_assetStreamingLogger, __FILE__, __LINE__, message);
		}
		asset->m_uploadSubmission = token;
	}
}

void AssetStreaming::SettleUploads() noexcept
{
	std::erase_if(
		m_retirements,
		[this](const Retirement& retirement)
		{
			const bool bSettled = m_commandListExecutor.IsSubmissionStateComplete(retirement.LastUse);
			m_residentBytes -= bSettled ? retirement.Bytes : 0;
			return bSettled;
		});

	std::erase_if(
		m_assets,
		[this](const std::unique_ptr<StreamedAsset>& asset)
		{
			if (!asset->m_uploadSubmission || !m_commandListExecutor.IsSubmissionComplete(asset->m_uploadSubmission))
			{
				return false;
			}
			if (asset->m_bCancelled)
			{
				m_residentBytes -= asset->m_uploadBytes;
				return true;
			}
			asset->Activate();
			return true;
		});
}

void AssetStreaming::Retire(std::uint64_t residentBytes)
{
	const RhiSubmissionState lastUse = m_commandListExecutor.CaptureLastSubmittedState();
	m_retirements.push_back({.Bytes = residentBytes, .LastUse = lastUse});
}
