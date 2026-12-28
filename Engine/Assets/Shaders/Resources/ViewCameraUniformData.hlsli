// The camera of the view: its transforms and clip planes.

#pragma once

cbuffer ViewCamera
{
	row_major float4x4 WorldToViewMatrix;
	row_major float4x4 ViewToClipMatrix;
	row_major float4x4 WorldToClipMatrix;
	row_major float4x4 ViewToWorldMatrix;

	float NearZ;
	float FarZ;
};
