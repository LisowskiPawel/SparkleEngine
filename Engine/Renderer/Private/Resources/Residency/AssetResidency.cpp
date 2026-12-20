#include "../../PCH.h"

#include "Resources/Residency/AssetResidency.h"

#include "RHI/Public/Commands/RhiCommandSubmissionService.h"

#include <algorithm>

static bool HasUploadReservation(AssetResidencyState state) noexcept
{
	return state == AssetResidencyState::Uploading || state == AssetResidencyState::DiscardingUpload;
}

AssetResidency::AssetResidency(AssetResidencyBudget budget) noexcept :
	m_budget(budget)
{
}

std::optional<AssetGenerationHandle> AssetResidency::BeginGeneration(std::uint64_t assetKey, std::uint32_t generation) noexcept
{
	if (assetKey == 0 || generation == 0)
	{
		return std::nullopt;
	}

	const AssetGenerationHandle handle{.AssetKey = assetKey, .Generation = generation};
	const auto existing = std::find_if(m_generations.begin(), m_generations.end(), [handle](const AssetGenerationStatus& candidate) noexcept { return candidate.Handle == handle; });
	if (existing != m_generations.end() && existing->State != AssetResidencyState::Retired)
	{
		return handle;
	}
	if (existing != m_generations.end())
	{
		m_generations.erase(existing);
	}

	const auto newerGeneration = std::find_if(
		m_generations.begin(),
		m_generations.end(),
		[handle](const AssetGenerationStatus& candidate) noexcept { return candidate.Handle.AssetKey == handle.AssetKey && candidate.Handle.Generation > handle.Generation; });

	if (newerGeneration != m_generations.end())
	{
		return std::nullopt;
	}
	if (!HasRequestCapacity())
	{
		return std::nullopt;
	}

	PruneTerminalGenerations();
	m_generations.push_back(AssetGenerationStatus{.Handle = handle, .State = AssetResidencyState::Reading});
	++m_counters.RequestBacklog;
	return handle;
}

bool AssetResidency::BeginDecoding(AssetGenerationHandle handle, std::uint64_t reservedDecodedBytes) noexcept
{
	AssetGenerationStatus* generation = FindMutable(handle);
	if (generation == nullptr || generation->State != AssetResidencyState::Reading || reservedDecodedBytes > m_budget.MaximumDecodedBytes - m_counters.DecodedBytes)
	{
		return false;
	}
	generation->State = AssetResidencyState::Decoding;
	generation->DecodedBytes = reservedDecodedBytes;
	m_counters.DecodedBytes += reservedDecodedBytes;
	return true;
}

bool AssetResidency::PublishReadyForUpload(AssetGenerationHandle handle, std::uint64_t decodedBytes, std::uint64_t uploadBytes) noexcept
{
	AssetGenerationStatus* generation = FindMutable(handle);
	if (generation == nullptr || (generation->State != AssetResidencyState::Reading && generation->State != AssetResidencyState::Decoding))
	{
		return false;
	}
	if (decodedBytes > m_budget.MaximumDecodedBytes - (m_counters.DecodedBytes - generation->DecodedBytes) || uploadBytes > m_budget.MaximumPendingUploadBytes)
	{
		return false;
	}

	m_counters.DecodedBytes -= generation->DecodedBytes;
	generation->State = AssetResidencyState::ReadyForUpload;
	generation->DecodedBytes = decodedBytes;
	generation->UploadBytes = uploadBytes;
	m_counters.DecodedBytes += decodedBytes;
	return true;
}

bool AssetResidency::BeginUpload(AssetGenerationHandle handle) noexcept
{
	AssetGenerationStatus* generation = FindMutable(handle);
	if (generation == nullptr || generation->State != AssetResidencyState::ReadyForUpload || generation->UploadBytes > m_budget.MaximumPendingUploadBytes - m_counters.PendingUploadBytes
		|| generation->UploadBytes > m_budget.MaximumResidentBytes - m_counters.ResidentBytes)
	{
		return false;
	}

	generation->State = AssetResidencyState::Uploading;
	generation->ResidentBytes = generation->UploadBytes;
	m_counters.ResidentBytes += generation->ResidentBytes;
	m_counters.PendingUploadBytes += generation->UploadBytes;
	return true;
}

bool AssetResidency::RecordUploadSubmission(AssetGenerationHandle handle, RhiSubmissionToken completionToken, std::uint64_t residentBytes) noexcept
{
	AssetGenerationStatus* generation = FindMutable(handle);
	if (generation == nullptr)
	{
		return false;
	}
	if (!HasUploadReservation(generation->State) || !completionToken.IsValid())
	{
		return false;
	}
	if (residentBytes > m_budget.MaximumResidentBytes - (m_counters.ResidentBytes - generation->ResidentBytes))
	{
		return false;
	}

	generation->Completion.MarkUsed(completionToken);
	m_counters.ResidentBytes = m_counters.ResidentBytes - generation->ResidentBytes + residentBytes;
	generation->ResidentBytes = residentBytes;
	return true;
}

bool AssetResidency::Cancel(AssetGenerationHandle handle) noexcept
{
	AssetGenerationStatus* generation = FindMutable(handle);
	if (generation == nullptr)
	{
		return false;
	}

	switch (generation->State)
	{
		case AssetResidencyState::Uploading:
			generation->State = AssetResidencyState::DiscardingUpload;
			return true;
		case AssetResidencyState::Resident:
			generation->State = AssetResidencyState::Evicting;
			return true;
		case AssetResidencyState::Reading:
		case AssetResidencyState::Decoding:
		case AssetResidencyState::ReadyForUpload:
			ReleaseRequestBudget(*generation);
			generation->State = AssetResidencyState::Retired;
			return true;
		default:
			return false;
	}
}

bool AssetResidency::BeginEviction(AssetGenerationHandle handle, const RhiSubmissionState& lastUse) noexcept
{
	AssetGenerationStatus* generation = FindMutable(handle);
	if (generation == nullptr || generation->State != AssetResidencyState::Resident)
	{
		return false;
	}

	generation->Completion = lastUse;
	generation->State = AssetResidencyState::Evicting;
	return true;
}

void AssetResidency::Poll(RhiCommandSubmissionService& submissions) noexcept
{
	for (AssetGenerationStatus& generation : m_generations)
	{
		const bool bHasUpload = HasUploadReservation(generation.State);
		const bool bEvicting = generation.State == AssetResidencyState::Evicting;
		if (!bHasUpload && !bEvicting)
		{
			continue;
		}

		// An upload can be discarded before recording has returned its submission token.
		const bool bHasCompletion = bEvicting || generation.Completion.Values != RhiSubmissionState{}.Values;
		if (!bHasCompletion || !submissions.IsSubmissionStateComplete(generation.Completion))
		{
			continue;
		}

		if (bHasUpload)
		{
			m_counters.PendingUploadBytes -= generation.UploadBytes;
			ReleaseRequestBudget(generation);
			if (generation.State == AssetResidencyState::Uploading)
			{
				generation.State = AssetResidencyState::Resident;
				continue;
			}
		}

		m_counters.ResidentBytes -= generation.ResidentBytes;
		generation.State = AssetResidencyState::Retired;
	}
}

const AssetGenerationStatus* AssetResidency::Find(AssetGenerationHandle handle) const noexcept
{
	const auto generation = std::find_if(m_generations.begin(), m_generations.end(), [handle](const AssetGenerationStatus& candidate) noexcept { return candidate.Handle == handle; });
	return generation != m_generations.end() ? &*generation : nullptr;
}

AssetResidencyState AssetResidency::GetState(AssetGenerationHandle handle) const noexcept
{
	const AssetGenerationStatus* generation = Find(handle);
	return generation != nullptr ? generation->State : AssetResidencyState::Unloaded;
}

AssetGenerationStatus* AssetResidency::FindMutable(AssetGenerationHandle handle) noexcept
{
	return const_cast<AssetGenerationStatus*>(std::as_const(*this).Find(handle));
}

void AssetResidency::ReleaseRequestBudget(AssetGenerationStatus& generation) noexcept
{
	m_counters.DecodedBytes -= generation.DecodedBytes;
	generation.DecodedBytes = 0;
	--m_counters.RequestBacklog;
}

void AssetResidency::PruneTerminalGenerations() noexcept
{
	if (m_generations.size() < m_budget.MaximumRequestBacklog)
	{
		return;
	}

	m_generations.erase(
		std::remove_if(m_generations.begin(), m_generations.end(), [](const AssetGenerationStatus& generation) noexcept { return generation.State == AssetResidencyState::Retired; }),
		m_generations.end());
}
