#pragma once

#include "RHI/Public/Diagnostics/ExternalCaptureProvider.h"

namespace ExternalToolActivity
{
	bool HasGraphicsCapture(ExternalCaptureProvider allowedProvider = ExternalCaptureProvider::None) noexcept;
	bool HasTrace() noexcept;
}
