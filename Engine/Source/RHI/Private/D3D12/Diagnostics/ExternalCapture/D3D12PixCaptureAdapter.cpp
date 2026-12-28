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
		if (FAILED(result))
		{
			error = "PIX could not begin GPU capture.";
			return false;
		}
		return true;
	}

	ExternalCaptureNativeResult End(const ExternalCaptureNativeTarget&) override
	{
		const auto result = PIXEndCapture(FALSE);
		if (FAILED(result))
		{
			return {.State = ExternalCaptureState::Quarantined, .Message = "PIX could not end capture. Restart before retrying."};
		}

		std::error_code error;
		const auto size = std::filesystem::file_size(m_artifact, error);
		if (error || size == 0)
		{
			return {.Message = "PIX ended capture without producing a readable artifact."};
		}
		return {.State = ExternalCaptureState::Completed, .Artifact = m_artifact, .Message = "PIX capture saved."};
	}

private:
	std::filesystem::path m_artifact;
};
#endif

std::unique_ptr<ExternalCaptureAdapter> CreatePixCaptureAdapter(std::string& error)
{
#if SPARKLE_RHI_WITH_PIX_CAPTURE
	if (PIXLoadLatestWinPixGpuCapturerLibrary())
	{
		return std::make_unique<PixCaptureAdapter>();
	}
	error = "PIX GPU Capturer is not installed or could not be loaded.";
#else
	error = "Official PIX capture headers were unavailable when this build was configured.";
#endif
	return {};
}
