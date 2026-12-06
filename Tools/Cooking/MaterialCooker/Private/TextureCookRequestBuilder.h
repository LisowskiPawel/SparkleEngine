#pragma once

#include "TextureCookRequestList.h"

struct ImportedTextureSource;

TextureCookRequest BuildTextureCookRequest(const ImportedTextureSource& textureSource);
