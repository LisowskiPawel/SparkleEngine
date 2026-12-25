// The UI's drawing for one frame, in a form that can cross from the thread that builds it to the thread that renders it.

#include "Renderer/Public/UI/UiRenderPacket.h"

bool UiRenderPacket::HasDrawData() const noexcept
{
	return DisplaySize[0] > 0.0f && DisplaySize[1] > 0.0f && !Commands.empty();
}
