#pragma once

#include "TextureCooker/Public/TextureCookRequestList.h"

struct ImportedTextureSource;

TextureCookRequest BuildTextureCookRequest(const ImportedTextureSource& textureSource);
