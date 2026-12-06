#include "PCH.h"
#include "Diagnostics/ExternalCapture/ExternalCaptureAdapter.h"
#include "Diagnostics/RhiExternalCapture.h"

bool HasInstalledExternalCaptureProvider() noexcept
{
	static const bool bInstalled = []
	{
		if (IsRenderDocCaptureInstalled())
		{
			return true;
		}
		return IsPixCaptureInstalled() || IsNsightCaptureInstalled();
	}();

	return bInstalled;
}
