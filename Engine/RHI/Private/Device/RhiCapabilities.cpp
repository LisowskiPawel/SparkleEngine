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

const char* RhiExternalFeatureBridgeKindToString(ERhiExternalFeatureBridgeKind kind) noexcept
{
	switch (kind)
	{
		case ERhiExternalFeatureBridgeKind::Interposer:
			return "Interposer";
		case ERhiExternalFeatureBridgeKind::ManualIntegration:
			return "ManualIntegration";
		case ERhiExternalFeatureBridgeKind::None:
		default:
			return "None";
	}
}
