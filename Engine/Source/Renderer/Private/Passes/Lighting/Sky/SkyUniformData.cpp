#include "Passes/Lighting/Sky/SkyUniformData.h"

SkyUniformData MakeSkyUniformData(const RenderSkyData& sky) noexcept
{
	return SkyUniformData{.Color = sky.color, .Brightness = sky.brightness, .Enabled = sky.bEnabled ? 1u : 0u};
}
