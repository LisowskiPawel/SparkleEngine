#pragma once

#include "ViewportContracts.h"
#include "Renderer/Public/UI/UiTextureHandle.h"

struct SPARKLE_RENDERER_API ViewportPresentationSnapshot final
{
	ViewportRenderProducts Products;
	UiTextureHandle Texture;
};

static_assert(sizeof(ViewportPresentationSnapshot) <= 2048);
