#pragma once

#include "Commands/CommandRecordingContext.h"

class D3D12RenderHardwareInterface;
class D3D12Rhi;

class D3D12CommandRecordingContext final : public CommandRecordingContext
{
public:
	D3D12CommandRecordingContext(D3D12Rhi& rhi, D3D12RenderHardwareInterface& hardwareInterface, std::uint32_t maximumFramesInFlight) noexcept;
	~D3D12CommandRecordingContext() noexcept override;

	RhiSubmissionToken SubmitBatch(std::span<RhiCommandRecordingLease> leases, const RhiSubmissionState& waits = {}) noexcept;

private:
	void WaitForSubmission(RhiSubmissionToken token) noexcept override;

	D3D12Rhi& m_rhi;
};
