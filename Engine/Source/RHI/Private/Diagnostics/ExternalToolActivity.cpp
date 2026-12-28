// Detects graphics debuggers and profilers that are attached to the process.

#include "Diagnostics/ExternalToolActivity.h"

#include <Windows.h>

bool ExternalToolActivity::HasGraphicsCapture(ExternalCaptureProvider allowedProvider) noexcept
{
	const bool bPix = allowedProvider != ExternalCaptureProvider::Pix && GetModuleHandleW(L"WinPixGpuCapturer.dll") != nullptr;
	const bool bRenderDoc = allowedProvider != ExternalCaptureProvider::RenderDoc && GetModuleHandleW(L"renderdoc.dll") != nullptr;
	const bool bNsight = allowedProvider != ExternalCaptureProvider::Nsight && GetModuleHandleW(L"ngfx-capture-injection.dll") != nullptr;
	const bool bPixOrRenderDoc = bPix || bRenderDoc;
	const bool bGraphicsCapture = bPixOrRenderDoc || bNsight;
	return bGraphicsCapture;
}

bool ExternalToolActivity::HasTrace() noexcept
{
	const bool bTrace = GetModuleHandleW(L"WarpVizTarget.dll") != nullptr || GetModuleHandleW(L"ToolsInjection64.dll") != nullptr;
	return bTrace;
}
