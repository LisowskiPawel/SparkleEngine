// The sky's tint and enable switch, and the luminance and rotation of its two images.

#pragma once

cbuffer Sky
{
	float3 SkyColor;
	uint SkyEnabled;

	// A luminance is in candela per square metre of a texel of value one, and a rotation turns its image about the up axis,
	// from +X toward +Z.
	float SkyLuminance;
	float SkyRotationRadians;
	float SecondSkyLuminance;
	float SecondSkyRotationRadians;
};
