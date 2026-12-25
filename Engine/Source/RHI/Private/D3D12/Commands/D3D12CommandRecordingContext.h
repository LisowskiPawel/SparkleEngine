#pragma once

#include "Commands/CommandRecordingContext.h"

class D3D12DynamicRhi;
class D3D12Device;

class D3D12CommandRecordingContext final : public CommandRecordingContext
{
public:
	D3D12CommandRecordingContext(D3D12Device& device, D3D12DynamicRhi& hardwareInterface, std::uint32_t maximumFramesInFlight) noexcept;
	~D3D12CommandRecordingContext() noexcept override;

	RhiSubmissionToken SubmitBatch(std::span<RhiCommandRecordingLease> leases, const RhiSubmissionState& waits = {}) noexcept;

private:
	void WaitForSubmission(RhiSubmissionToken token) noexcept override;

	D3D12Device& m_device;
};
