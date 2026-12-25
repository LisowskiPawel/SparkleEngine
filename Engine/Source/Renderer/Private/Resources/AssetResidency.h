// Budgets asset requests through reading, decoding, upload and retirement so residency stays within fixed byte limits.

#pragma once

#include "RHI/Public/Commands/RhiQueue.h"

#include <cstdint>
#include <vector>

class RhiCommandListExecutor;

enum class AssetResidencyState : std::uint8_t
{
	Queued,
	Reading,
	Decoding,
	ReadyForUpload,
	Uploading,
	DiscardingUpload,
	Resident,
	Retired,
};

struct AssetResidencyRequest final
{
	AssetResidencyState State = AssetResidencyState::Queued;
	std::uint64_t DecodedBytes = 0;
	std::uint64_t UploadBytes = 0;
	RhiSubmissionToken Upload;
};

struct AssetResidencyBudget final
{
	std::uint64_t MaximumDecodedBytes = 512ull * 1024ull * 1024ull;
	std::uint64_t MaximumPendingUploadBytes = 256ull * 1024ull * 1024ull;
	std::uint64_t MaximumResidentBytes = 2ull * 1024ull * 1024ull * 1024ull;
	std::uint32_t MaximumRequestBacklog = 256;
};

class AssetResidency final
{
public:
	explicit AssetResidency(AssetResidencyBudget budget = {}) noexcept;

	bool BeginRequest(AssetResidencyRequest& request) noexcept;
	bool BeginDecoding(AssetResidencyRequest& request, std::uint64_t reservedDecodedBytes) noexcept;
	bool PublishReadyForUpload(AssetResidencyRequest& request, std::uint64_t decodedBytes, std::uint64_t uploadBytes) noexcept;
	bool BeginUpload(AssetResidencyRequest& request) noexcept;
	static bool RecordUploadSubmission(AssetResidencyRequest& request, RhiSubmissionToken token) noexcept;
	void Cancel(AssetResidencyRequest& request) noexcept;
	void SettleUpload(AssetResidencyRequest& request, const RhiCommandListExecutor& submissions) noexcept;
	void Retire(std::uint64_t bytes, const RhiSubmissionState& lastUse);
	void SettleRetirements(const RhiCommandListExecutor& submissions) noexcept;

	bool HasRequestCapacity() const noexcept { return m_requestBacklog < m_budget.MaximumRequestBacklog; }
	const AssetResidencyBudget& GetBudget() const noexcept { return m_budget; }

private:
	void ReleaseRequestBudget(AssetResidencyRequest& request) noexcept;

	struct Retirement final
	{
		std::uint64_t Bytes;
		RhiSubmissionState LastUse;
	};

	AssetResidencyBudget m_budget;
	std::uint64_t m_decodedBytes = 0;
	std::uint64_t m_pendingUploadBytes = 0;
	// Includes upload reservations and allocations retained until retirement.
	std::uint64_t m_residentBytes = 0;
	std::uint32_t m_requestBacklog = 0;
	std::vector<Retirement> m_retirements;
};
