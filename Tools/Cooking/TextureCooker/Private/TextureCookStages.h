// The stages that turn a source texture file into cooked pixels.

#pragma once

#include "TextureCooker/Public/TextureCooker.h"

#include <DirectXTex.h>

#include <string_view>

// Throws when a DirectXTex operation failed, naming the operation.
void CheckTextureOperation(HRESULT result, std::string_view operation);

// Rejects a source whose size, layout or encoding the cooked texture format cannot hold.
DirectX::ScratchImage LoadTextureSource(const TextureCookRequest& request);

DirectX::ScratchImage ProcessTexture(const TextureCookPolicy& policy, DirectX::ScratchImage source);
DirectX::ScratchImage UnpackTextureChannel(const DirectX::ScratchImage& pixels, TextureChannelMask mask);
