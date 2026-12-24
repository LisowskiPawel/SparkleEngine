#include "SourceLoading/TextureSource.h"
#include "TextureCooker/Public/TextureCookRequestList.h"
#include "RHI/Public/Textures/CookedTextureAsset.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <bit>

using namespace DirectX;

static bool IsSupportedFormat(DXGI_FORMAT format)
{
	switch (MakeLinear(format))
	{
		case DXGI_FORMAT_R8_UNORM:
		case DXGI_FORMAT_R16_UNORM:
		case DXGI_FORMAT_R8G8B8A8_UNORM:
		case DXGI_FORMAT_B8G8R8A8_UNORM:
		case DXGI_FORMAT_R16G16B16A16_UNORM:
		case DXGI_FORMAT_R16G16B16A16_FLOAT:
		case DXGI_FORMAT_R32G32B32A32_FLOAT:
		case DXGI_FORMAT_BC1_UNORM:
		case DXGI_FORMAT_BC2_UNORM:
		case DXGI_FORMAT_BC3_UNORM:
		case DXGI_FORMAT_BC4_UNORM:
		case DXGI_FORMAT_BC4_SNORM:
		case DXGI_FORMAT_BC5_UNORM:
		case DXGI_FORMAT_BC5_SNORM:
		case DXGI_FORMAT_BC6H_UF16:
		case DXGI_FORMAT_BC7_UNORM:
			return true;
		default:
			return false;
	}
}

void ValidateTextureSource(const TexMetadata& metadata, const TextureCookPolicy& policy)
{
	const bool bDimensionsInRange = metadata.width > 0 && metadata.width <= kMaximumCookedTextureDimension;
	const bool bHeightInRange = metadata.height > 0 && metadata.height <= kMaximumCookedTextureDimension;
	const bool bLayersInRange = metadata.arraySize > 0 && metadata.arraySize <= kMaximumCookedTextureArraySize;
	if (!bDimensionsInRange || !bHeightInRange || !bLayersInRange || metadata.dimension != TEX_DIMENSION_TEXTURE2D || metadata.depth != 1)
	{
		throw Diagnostics::Error("Texture metadata exceeds supported 2D/array dimensions.");
	}
	if (metadata.IsCubemap() && (metadata.arraySize != 6 || metadata.width != metadata.height))
	{
		throw Diagnostics::Error("A texture cube must contain exactly six square faces.");
	}
	if (metadata.IsCubemap() != policy.IsCube())
	{
		throw Diagnostics::Error("Texture request dimension does not match its source container.");
	}
	if (metadata.mipLevels == 0 || metadata.mipLevels > std::bit_width(std::max(metadata.width, metadata.height)))
	{
		throw Diagnostics::Error("Source mip count exceeds its complete 2D chain.");
	}

	if (!IsSupportedFormat(metadata.format))
	{
		throw Diagnostics::Error("Unsupported source texture encoding.");
	}
}
