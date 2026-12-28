// Describes what the active device supports, so clients choose features without knowing the API.

#include "RHI/Public/Core/RhiCapabilities.h"

const RhiFormatSupport* RhiCapabilities::FindFormatSupport(PixelFormat format) const noexcept
{
	for (const RhiFormatSupport& support : FormatSupport)
	{
		if (support.Format == format)
		{
			return &support;
		}
	}

	return nullptr;
}
