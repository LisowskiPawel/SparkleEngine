// Names the GPU queues and tracks which submissions on them have completed.

#pragma once

#include "RHI/Public/RHIAPI.h"

#include <array>
#include <cstdint>

enum class RhiQueueType : std::uint8_t
{
	Graphics = 0,
	Compute,
	Copy,
	Count,
};

constexpr std::size_t RhiQueueTypeCount = static_cast<std::size_t>(RhiQueueType::Count);

SPARKLE_RHI_API bool IsRhiQueueTypeValid(RhiQueueType queue) noexcept;

SPARKLE_RHI_API std::size_t RhiQueueTypeToIndex(RhiQueueType queue) noexcept;

SPARKLE_RHI_API const char* RhiQueueTypeToString(RhiQueueType queue) noexcept;

struct RhiSubmissionToken final
{
	RhiQueueType Queue = RhiQueueType::Graphics;
	std::uint64_t Value = 0;

	SPARKLE_RHI_API bool IsValid() const noexcept;

	explicit operator bool() const noexcept
	{
		const bool bValid = IsValid();
		return bValid;
	}

	constexpr bool operator==(const RhiSubmissionToken&) const noexcept = default;
};

struct RhiSubmissionState final
{
	std::array<std::uint64_t, RhiQueueTypeCount> Values{};

	SPARKLE_RHI_API void Clear() noexcept;

	SPARKLE_RHI_API void MarkUsed(RhiSubmissionToken token) noexcept;

	SPARKLE_RHI_API RhiSubmissionToken GetToken(RhiQueueType queue) const noexcept;

	SPARKLE_RHI_API bool IsComplete(const std::array<std::uint64_t, RhiQueueTypeCount>& completedValues) const noexcept;
};

struct RhiQueueCapability final
{
	bool bSupported = false;
	bool bIndependent = false;
};

struct RhiQueueCapabilities final
{
	SPARKLE_RHI_API void Set(RhiQueueType queue, bool bSupported, bool bIndependent) noexcept;

	SPARKLE_RHI_API RhiQueueCapability Get(RhiQueueType queue) const noexcept;

	SPARKLE_RHI_API bool Supports(RhiQueueType queue) const noexcept;

	SPARKLE_RHI_API bool SupportsIndependent(RhiQueueType queue) const noexcept;

	std::array<RhiQueueCapability, RhiQueueTypeCount> Entries{};
};
