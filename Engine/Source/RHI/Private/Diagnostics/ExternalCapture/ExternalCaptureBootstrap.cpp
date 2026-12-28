// Selects the adapter of the requested capture tool and refuses to combine it with another injected tool.

#include "PCH.h"
#include "Diagnostics/ExternalCapture/ExternalCaptureAdapter.h"
#include "Core/Public/Diagnostics/Verify.h"

#include "Diagnostics/ExternalToolActivity.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_externalCaptureBootstrapLogger, "RHI.ExternalCapture.Bootstrap");

std::unique_ptr<ExternalCaptureAdapter> CreateExternalCaptureAdapter(RhiBackendApi api, ExternalCaptureProvider provider, const std::filesystem::path& artifactRoot, std::string& error)
{
	if (ExternalToolActivity::HasGraphicsCapture(provider) || ExternalToolActivity::HasTrace())
	{
		error = "Another graphics tool is injected. Restart with one capture tool.";
		return {};
	}

	std::unique_ptr<ExternalCaptureAdapter> adapter;
	if (provider == ExternalCaptureProvider::RenderDoc)
	{
		adapter = CreateRenderDocCaptureAdapter(error);
	}
	else if (provider == ExternalCaptureProvider::Nsight)
	{
		adapter = CreateNsightCaptureAdapter(api, artifactRoot, error);
	}
	else if (api == RhiBackendApi::D3D12 && provider == ExternalCaptureProvider::Pix)
	{
		adapter = CreatePixCaptureAdapter(error);
	}
	else
	{
		error = "PIX GPU capture requires D3D12.";
	}

	if (adapter == nullptr && ExternalToolActivity::HasGraphicsCapture())
	{
		Diagnostics::Fatal(g_externalCaptureBootstrapLogger, __FILE__, __LINE__, error);
	}
	return adapter;
}
