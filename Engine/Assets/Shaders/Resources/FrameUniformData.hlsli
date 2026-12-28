// Per-frame constants every pass can read.

#pragma once

cbuffer Frame
{
	uint FrameIndex;
	float DeltaTimeSeconds;
};
