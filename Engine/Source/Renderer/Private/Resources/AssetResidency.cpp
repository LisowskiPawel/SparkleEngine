// Budgets how much asset data may be loading, uploading and resident on the GPU at once.

#include "PCH.h"

#include "Resources/AssetResidency.h"

#include "RHI/Public/Commands/RhiCommandListExecutor.h"

static bool HasUploadReservation(AssetResidencyState state) noexcept
{
	return state == AssetResidencyState::Uploading || state == AssetResidencyState::DiscardingUpload;
}

AssetResidency::AssetResidency(AssetResidencyBudget budget) noexcept :
	m_budget(budget)
{
}

bool AssetResidency::BeginRequest(AssetResidencyRequest& request) noexcept
{
	if (request.State != AssetResidencyState::Queued || !HasRequestCapacity())
	{
		return false;
	}
	request.State = AssetResidencyState::Reading;
	++m_requestBacklog;
	return true;
}

bool AssetResidency::BeginDecoding(AssetResidencyRequest& request, std::uint64_t reservedDecodedBytes) noexcept
{
	if (request.State != AssetResidencyState::Reading || reservedDecodedBytes > m_budget.MaximumDecodedBytes - m_decodedBytes)
	{
		return false;
	}
	request.State = AssetResidencyState::Decoding;
	request.DecodedBytes = reservedDecodedBytes;
	m_decodedBytes += reservedDecodedBytes;
	return true;
}

bool AssetResidency::PublishReadyForUpload(AssetResidencyRequest& request, std::uint64_t decodedBytes, std::uint64_t uploadBytes) noexcept
{
	if (request.State != AssetResidencyState::Decoding)
	{
		return false;
	}
	const std::uint64_t unreservedBytes = m_budget.MaximumDecodedBytes - (m_decodedBytes - request.DecodedBytes);
	if (decodedBytes > unreservedBytes || uploadBytes > m_budget.MaximumPendingUploadBytes)
	{
		return false;
	}

	m_decodedBytes = m_decodedBytes - request.DecodedBytes + decodedBytes;
	request.State = AssetResidencyState::ReadyForUpload;
	request.DecodedBytes = decodedBytes;
	request.UploadBytes = uploadBytes;
	return true;
}

bool AssetResidency::BeginUpload(AssetResidencyRequest& request) noexcept
{
	const bool bFitsUpload = request.UploadBytes <= m_budget.MaximumPendingUploadBytes - m_pendingUploadBytes;
	const bool bFitsResident = request.UploadBytes <= m_budget.MaximumResidentBytes - m_residentBytes;
	if (request.State != AssetResidencyState::ReadyForUpload || !bFitsUpload || !bFitsResident)
	{
		return false;
	}

	request.State = AssetResidencyState::Uploading;
	m_residentBytes += request.UploadBytes;
	m_pendingUploadBytes += request.UploadBytes;
	return true;
}

bool AssetResidency::RecordUploadSubmission(AssetResidencyRequest& request, RhiSubmissionToken token) noexcept
{
	if (!HasUploadReservation(request.State) || request.Upload)
	{
		return true;
	}
	if (!token)
	{
		return false;
	}
	request.Upload = token;
	return true;
}

void AssetResidency::Cancel(AssetResidencyRequest& request) noexcept
{
	switch (request.State)
	{
		case AssetResidencyState::Uploading:
			request.State = AssetResidencyState::DiscardingUpload;
			return;
		case AssetResidencyState::Reading:
		case AssetResidencyState::Decoding:
		case AssetResidencyState::ReadyForUpload:
			ReleaseRequestBudget(request);
			[[fallthrough]];
		case AssetResidencyState::Queued:
			request.State = AssetResidencyState::Retired;
			return;
		default:
			return;
	}
}

void AssetResidency::SettleUpload(AssetResidencyRequest& request, const RhiCommandListExecutor& submissions) noexcept
{
	if (!HasUploadReservation(request.State) || !request.Upload || !submissions.IsSubmissionComplete(request.Upload))
	{
		return;
	}

	m_pendingUploadBytes -= request.UploadBytes;
	ReleaseRequestBudget(request);
	if (request.State == AssetResidencyState::Uploading)
	{
		request.State = AssetResidencyState::Resident;
		return;
	}

	m_residentBytes -= request.UploadBytes;
	request.State = AssetResidencyState::Retired;
}

void AssetResidency::Retire(std::uint64_t bytes, const RhiSubmissionState& lastUse)
{
	if (!m_retirements.empty() && m_retirements.back().LastUse.Values == lastUse.Values)
	{
		m_retirements.back().Bytes += bytes;
		return;
	}
	m_retirements.push_back({bytes, lastUse});
}

void AssetResidency::SettleRetirements(const RhiCommandListExecutor& submissions) noexcept
{
	std::erase_if(m_retirements,
	              [&](const Retirement& retirement)
	              {
		              if (!submissions.IsSubmissionStateComplete(retirement.LastUse))
		              {
			              return false;
		              }
		              m_residentBytes -= retirement.Bytes;
		              return true;
	              });
}

void AssetResidency::ReleaseRequestBudget(AssetResidencyRequest& request) noexcept
{
	m_decodedBytes -= request.DecodedBytes;
	request.DecodedBytes = 0;
	--m_requestBacklog;
}
