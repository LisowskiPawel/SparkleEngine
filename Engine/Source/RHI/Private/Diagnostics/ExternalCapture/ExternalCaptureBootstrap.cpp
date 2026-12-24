#include "PCH.h"
#include "Diagnostics/ExternalCapture/ExternalCaptureAdapter.h"
#include "Core/Public/Diagnostics/Verify.h"

#include "Diagnostics/ExternalToolActivity.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_externalCaptureBootstrapLogger, "RHI.ExternalCapture.Bootstrap");

std::unique_ptr<ExternalCaptureAdapter> CreateExternalCaptureAdapter(ERhiBackendApi api, ExternalCaptureProvider provider, std::string& error)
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
	else if (api == ERhiBackendApi::D3D12 && provider == ExternalCaptureProvider::Pix)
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
