#pragma once

#include "TextureCooker/Public/TextureCookRequestList.h"
#include <DirectXTex.h>

#include <string_view>

void CheckTextureOperation(HRESULT result, std::string_view operation);

bool CanPreserveTextureBlocks(const TextureCookPolicy& policy, DXGI_FORMAT format);
DirectX::ScratchImage ProcessTexture(const TextureCookPolicy& policy, DirectX::ScratchImage source);
