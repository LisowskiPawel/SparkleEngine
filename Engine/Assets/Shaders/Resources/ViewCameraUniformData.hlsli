// The camera of the view: its transforms and clip planes.

#pragma once

cbuffer ViewCamera
{
	row_major float4x4 ViewMTX;
	row_major float4x4 ProjectionMTX;
	row_major float4x4 ViewProjMTX;
	row_major float4x4 InvViewMTX;

	float NearZ;
	float FarZ;
};
