#pragma once

#include "RHI/Public/Commands/RhiQueue.h"
#include "RHI/Public/RHIAPI.h"

#include <cstdint>
#include <string>

class RhiCommandList;

struct RhiDiagnosticLabelColor
{
	std::uint8_t Red = 255;
	std::uint8_t Green = 255;
	std::uint8_t Blue = 255;
	std::uint8_t Alpha = 255;
};

struct RhiTimestampQueryHandle
{
	std::uint32_t Value = 0;

	constexpr explicit operator bool() const noexcept { return Value != 0; }
};

enum class ERhiDiagnosticMessageSeverity : std::uint8_t
{
	Verbose = 0,
	Info = 1,
	Warning = 2,
	Error = 3,
	Fatal = 4,
};

enum class ERhiDiagnosticMessageCategory : std::uint8_t
{
	General = 0,
	Validation = 1,
	Performance = 2,
	ResourceLifetime = 3,
	Shader = 4,
	Driver = 5,
	Capture = 6,
};

struct RhiDiagnosticMessage
{
	ERhiDiagnosticMessageSeverity Severity = ERhiDiagnosticMessageSeverity::Info;
	ERhiDiagnosticMessageCategory Category = ERhiDiagnosticMessageCategory::General;
	std::string Text = {};
};

class SPARKLE_RHI_API RhiDiagnostics
{
public:
	virtual ~RhiDiagnostics() noexcept;

	RhiDiagnostics(const RhiDiagnostics&) = delete;
	RhiDiagnostics& operator=(const RhiDiagnostics&) = delete;
	RhiDiagnostics(RhiDiagnostics&&) = delete;
	RhiDiagnostics& operator=(RhiDiagnostics&&) = delete;

	// Device-loss reports need scopes even when no marker consumer is active.
	bool RequiresBaselineScopes() const noexcept;
	virtual bool SupportsTimestampQueries() const noexcept = 0;
	virtual RhiTimestampQueryHandle AllocateTimestampQuery(ERhiQueueType queueType) = 0;
	virtual void ReleaseTimestampQuery(RhiTimestampQueryHandle query) noexcept = 0;
	virtual void WriteTimestamp(RhiCommandList& commandList, RhiTimestampQueryHandle query) noexcept = 0;
	virtual bool TryResolveTimestamp(RhiTimestampQueryHandle query, std::uint64_t& outTicks) const noexcept = 0;
	virtual double GetTimestampPeriodNanoseconds(RhiTimestampQueryHandle query) const noexcept = 0;
	virtual std::uint32_t GetTimestampValidBits(RhiTimestampQueryHandle query) const noexcept = 0;

protected:
	RhiDiagnostics() noexcept = default;
};
