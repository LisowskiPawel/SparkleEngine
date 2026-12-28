// Selects the adapter of the requested capture tool and refuses to combine it with another injected tool.

#include "PCH.h"
#include "Diagnostics/ExternalCapture/ExternalCaptureAdapter.h"
#include "Core/Public/Diagnostics/Verify.h"

#include "Diagnostics/ExternalToolActivity.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_externalCaptureBootstrapLogger, "RHI.ExternalCapture.Bootstrap");

std::unique_ptr<ExternalCaptureAdapter> CreateExternalCaptureAdapter(RhiBackendApi api, ExternalCaptureProvider provider, const std::filesystem::path& artifactRoot, std::string& error)
{
	const bool bCaptureEnabled = ExternalToolActivity::HasGraphicsCapture(provider) || ExternalToolActivity::HasTrace();
	if (bCaptureEnabled)
	{
		error = "Another graphics tool is injected. Restart with one capture tool.";
		return {};
	}

	std::unique_ptr<ExternalCaptureAdapter> adapter;
	const bool bIsRenderDoc = provider == ExternalCaptureProvider::RenderDoc;
	if (bIsRenderDoc)
	{
		adapter = CreateRenderDocCaptureAdapter(error);
	}
	else
	{
		const bool bIsNsight = provider == ExternalCaptureProvider::Nsight;
		if (bIsNsight)
		{
			adapter = CreateNsightCaptureAdapter(api, artifactRoot, error);
		}
		else
		{
			const bool bUseD3D12Capture = api == RhiBackendApi::D3D12 && provider == ExternalCaptureProvider::Pix;
			if (bUseD3D12Capture)
			{
				adapter = CreatePixCaptureAdapter(error);
			}
			else
			{
				error = "PIX GPU capture requires D3D12.";
			}
		}
	}

	const bool bMissingAdapter = adapter == nullptr && ExternalToolActivity::HasGraphicsCapture();
	if (bMissingAdapter)
	{
		Diagnostics::Fatal(g_externalCaptureBootstrapLogger, __FILE__, __LINE__, error);
	}

	return adapter;
}
