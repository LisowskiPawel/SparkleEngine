// The sky's color and the luminance and rotation of its two images as the shaders read them.

#include "ShaderData/SkyUniformData.h"

#include "Scene/Frame/RenderSceneFrame.h"

SkyUniformData MakeSkyUniformData(const RenderSky& sky) noexcept
{
	auto skyUniformData = SkyUniformData{
		.Color = sky.Color,
		.Enabled = sky.bEnabled ? 1u : 0u,
		.Luminance = sky.Image.Luminance,
		.RotationRadians = sky.RotationRadians + sky.Image.RotationRadians,
		.SecondLuminance = sky.SecondImage.Luminance,
		.SecondRotationRadians = sky.RotationRadians + sky.SecondImage.RotationRadians};
	return skyUniformData;
}
