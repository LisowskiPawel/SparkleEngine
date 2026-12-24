#include "PCH.h"

#include "Core/RhiCapabilities.h"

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
