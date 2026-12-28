// Lets PIX capture D3D12 work on request.

#include "PCH.h"
#include "Diagnostics/ExternalCapture/ExternalCaptureAdapter.h"

#include <Windows.h>

#if SPARKLE_RHI_WITH_PIX_CAPTURE
  #include <pix3.h>

class PixCaptureAdapter final : public ExternalCaptureAdapter
{
public:
	bool Begin(const ExternalCaptureNativeTarget&, const std::filesystem::path& path, std::string& error) override
	{
		m_artifact = path;
		m_artifact += L".wpix";
		PIXCaptureParameters parameters{};
		parameters.GpuCaptureParameters.FileName = m_artifact.c_str();
		const auto result = PIXBeginCapture(PIX_CAPTURE_GPU, &parameters);
		const bool bResultFailed = FAILED(result);
		if (bResultFailed)
		{
			error = "PIX could not begin GPU capture.";
			return false;
		}

		return true;
	}

	ExternalCaptureNativeResult End(const ExternalCaptureNativeTarget&) override
	{
		const auto result = PIXEndCapture(FALSE);
		const bool bResultFailed = FAILED(result);
		if (bResultFailed)
		{
			ExternalCaptureNativeResult resolvedEnd = {.State = ExternalCaptureState::Quarantined, .Message = "PIX could not end capture. Restart before retrying."};
			return resolvedEnd;
		}

		std::error_code error;
		const auto size = std::filesystem::file_size(m_artifact, error);
		const bool bMissingData = error || size == 0;
		if (bMissingData)
		{
			ExternalCaptureNativeResult resolvedEnd2 = {.Message = "PIX ended capture without producing a readable artifact."};
			return resolvedEnd2;
		}

		ExternalCaptureNativeResult resolvedEnd3 = {.State = ExternalCaptureState::Completed, .Artifact = m_artifact, .Message = "PIX capture saved."};
		return resolvedEnd3;
	}

private:
	std::filesystem::path m_artifact;
};
#endif

std::unique_ptr<ExternalCaptureAdapter> CreatePixCaptureAdapter(std::string& error)
{
#if SPARKLE_RHI_WITH_PIX_CAPTURE
	const bool bPIXLoadLatestWinPixGpuCapturerLibrary = static_cast<bool>(PIXLoadLatestWinPixGpuCapturerLibrary());
	if (bPIXLoadLatestWinPixGpuCapturerLibrary)
	{
		auto pixCaptureAdapter = std::make_unique<PixCaptureAdapter>();
		return pixCaptureAdapter;
	}

	error = "PIX GPU Capturer is not installed or could not be loaded.";
#else
	error = "Official PIX capture headers were unavailable when this build was configured.";
#endif

	return {};
}
