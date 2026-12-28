// Turns a decoded source image into the pixels, mip chain and block format its cook policy asks for.

#include "TextureCookStages.h"

#include "Core/Public/Diagnostics/Error.h"

#include <d3d11.h>
#include <wrl/client.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <span>
#include <utility>
#include <vector>

using namespace DirectX;

void CheckTextureOperation(HRESULT result, std::string_view operation)
{
	if (FAILED(result))
	{
		throw Diagnostics::Error(std::format("Texture {} failed (HRESULT {:#010x}).", operation, static_cast<std::uint32_t>(result)));
	}
}

static DXGI_FORMAT ApplyOutputIntent(DXGI_FORMAT format, const TextureCookPolicy& policy)
{
	const auto output = policy.IsSrgb() ? MakeSRGB(format) : MakeLinear(format);
	if (policy.IsSrgb() && !IsSRGB(output))
	{
		throw Diagnostics::Error("The selected texture encoding cannot represent sRGB output intent.");
	}

	return output;
}

static std::span<const Image> GetImages(const ScratchImage& texture) noexcept
{
	return {texture.GetImages(), texture.GetImageCount()};
}

static ScratchImage KeepBaseLevels(const ScratchImage& texture)
{
	const TexMetadata& metadata = texture.GetMetadata();
	std::vector<Image> levels;
	for (std::size_t item = 0; item < metadata.arraySize; ++item)
	{
		levels.push_back(*texture.GetImage(0, item, 0));
	}

	ScratchImage base;
	const auto result = metadata.IsCubemap() ? base.InitializeCubeFromImages(levels.data(), levels.size()) : base.InitializeArrayFromImages(levels.data(), levels.size());
	CheckTextureOperation(result, "select base levels");
	return base;
}

static ScratchImage DecodeWorkingPixels(ScratchImage source)
{
	const auto format = source.GetMetadata().format;
	if (format == DXGI_FORMAT_R32G32B32A32_FLOAT)
	{
		return source;
	}

	const DXGI_FORMAT linearFormat = MakeLinear(format);
	source.OverrideFormat(linearFormat);
	const auto images = GetImages(source);
	ScratchImage pixels;
	if (IsCompressed(format))
	{
		const auto result = Decompress(images.data(), images.size(), source.GetMetadata(), DXGI_FORMAT_R32G32B32A32_FLOAT, pixels);
		CheckTextureOperation(result, "decompress source");
	}
	else
	{
		const auto result = Convert(images.data(), images.size(), source.GetMetadata(), DXGI_FORMAT_R32G32B32A32_FLOAT, TEX_FILTER_FORCE_NON_WIC, TEX_THRESHOLD_DEFAULT, pixels);
		CheckTextureOperation(result, "convert source");
	}
	return pixels;
}

static XMVECTOR DecodeBc5Normal(XMVECTOR pixel, bool bSigned)
{
	auto xy = pixel;
	if (!bSigned)
	{
		const auto scaled = XMVectorScale(pixel, 2.0f);
		xy = XMVectorSubtract(scaled, g_XMOne);
	}
	const auto xyLengthSquared = XMVector2LengthSq(xy);
	const auto zSquared = XMVectorSubtract(g_XMOne, xyLengthSquared);
	const auto clampedZSquared = XMVectorMax(zSquared, g_XMZero);
	const auto z = XMVectorSqrt(clampedZSquared);
	const auto normal = XMVectorSetZ(xy, XMVectorGetX(z));
	const auto encodedNormal = XMVectorMultiplyAdd(normal, g_XMOneHalf, g_XMOneHalf);
	return XMVectorSetW(encodedNormal, XMVectorGetW(pixel));
}

static std::span<XMFLOAT4> WorkingPixelRow(const Image& image, std::size_t row) noexcept
{
	return {reinterpret_cast<XMFLOAT4*>(image.pixels + row * image.rowPitch), image.width};
}

// Above the clouds and the glow around the sun. Half or twice this limit changes the light of the engine's day skies by at
// most three percent (measured in Docs/Implementation/TimeOfDay.md), so its exact height hardly matters.
static constexpr float kMaximumSkyValue = 30.0f;

static XMVECTOR RemoveSunDisc(XMVECTOR pixel)
{
	const float brightest = std::max({XMVectorGetX(pixel), XMVectorGetY(pixel), XMVectorGetZ(pixel)});
	const auto limited = XMVectorScale(pixel, kMaximumSkyValue / std::max(brightest, kMaximumSkyValue));
	return XMVectorSetW(limited, XMVectorGetW(pixel));
}

static void RequireFinitePixel(XMVECTOR pixel)
{
	if (XMVector4IsNaN(pixel) || XMVector4IsInfinite(pixel))
	{
		throw Diagnostics::Error("Texture contains non-finite pixel data.");
	}
}

static void ApplySourcePolicy(std::span<const Image> images, const TextureCookPolicy& policy, DXGI_FORMAT sourceFormat, bool bFloatValues, bool bNativeFloat)
{
	const bool bDecodeSrgb = !bFloatValues && policy.colorProcessingPolicy == TextureColorProcessingPolicy::SrgbLinearize;
	const bool bRemoveSun = policy.colorProcessingPolicy == TextureColorProcessingPolicy::LinearWithoutSun;
	const bool bExtractChannel = policy.channelMask != TextureChannelMask::Rgba;
	const bool bSignedBc5 = sourceFormat == DXGI_FORMAT_BC5_SNORM;
	const bool bBc5 = sourceFormat == DXGI_FORMAT_BC5_UNORM || bSignedBc5;
	const bool bNormalBc5 = bBc5 && policy.textureGroup == TextureGroup::NormalMap;
	const bool bTransformsColor = bDecodeSrgb || bRemoveSun;
	const bool bTransformsPixels = bTransformsColor || bExtractChannel || bNormalBc5;
	if (!bTransformsPixels && !bNativeFloat)
	{
		return;
	}

	const unsigned channel = static_cast<unsigned>(policy.channelMask) - static_cast<unsigned>(TextureChannelMask::Red);
	for (const Image& image : images)
	{
		for (std::size_t row = 0; row < image.height; ++row)
		{
			for (XMFLOAT4& output : WorkingPixelRow(image, row))
			{
				auto pixel = XMLoadFloat4(&output);
				if (bNativeFloat)
				{
					RequireFinitePixel(pixel);
				}
				if (bDecodeSrgb)
				{
					pixel = XMColorSRGBToRGB(pixel);
				}
				if (bRemoveSun)
				{
					pixel = RemoveSunDisc(pixel);
				}
				if (bNormalBc5)
				{
					pixel = DecodeBc5Normal(pixel, bSignedBc5);
				}
				if (bExtractChannel)
				{
					const auto gray = XMVectorReplicate(XMVectorGetByIndex(pixel, channel));
					pixel = XMVectorSetW(gray, 1.0f);
				}
				if (bTransformsPixels)
				{
					XMStoreFloat4(&output, pixel);
				}
			}
		}
	}
}

static ScratchImage GenerateMips(ScratchImage pixels, TextureGroup group)
{
	const TexMetadata& metadata = pixels.GetMetadata();
	if (metadata.width == 1 && metadata.height == 1)
	{
		return pixels;
	}

	const bool bDiffuseOrEmissive = group == TextureGroup::Diffuse || group == TextureGroup::Emissive;
	const bool bCubicColor = bDiffuseOrEmissive || group == TextureGroup::SubsurfaceColor;
	const auto filter = bCubicColor ? TEX_FILTER_CUBIC : TEX_FILTER_LINEAR;
	const auto flags = static_cast<TEX_FILTER_FLAGS>(filter | TEX_FILTER_FORCE_NON_WIC | TEX_FILTER_SEPARATE_ALPHA);
	ScratchImage generated;
	const auto result = GenerateMipMaps(pixels.GetImages(), pixels.GetImageCount(), metadata, flags, 0, generated);
	CheckTextureOperation(result, "generate mip chain");
	return generated;
}

struct PixelProperties final
{
	bool bHasAlpha = false;
	bool bIsGray = true;
	bool bFitsUnsignedHalf = true;
};

static PixelProperties PrepareOutputPixels(std::span<const Image> images, bool bNormalMap)
{
	const auto alphaMask = XMVectorSelectControl(0, 0, 0, 1);
	PixelProperties properties;
	for (const Image& image : images)
	{
		for (std::size_t row = 0; row < image.height; ++row)
		{
			for (XMFLOAT4& pixel : WorkingPixelRow(image, row))
			{
				auto value = XMLoadFloat4(&pixel);
				if (bNormalMap)
				{
					const auto scaled = XMVectorScale(value, 2.0f);
					const auto normal = XMVector3Normalize(XMVectorSubtract(scaled, g_XMOne));
					const auto encoded = XMVectorScale(XMVectorAdd(normal, g_XMOne), 0.5f);
					value = XMVectorSelect(encoded, value, alphaMask);
					XMStoreFloat4(&pixel, value);
				}
				RequireFinitePixel(value);
				properties.bHasAlpha |= pixel.w != 1.0f;
				properties.bIsGray &= std::fabs(pixel.x - pixel.y) <= 1e-4f && std::fabs(pixel.x - pixel.z) <= 1e-4f;
				properties.bFitsUnsignedHalf &= std::max({pixel.x, pixel.y, pixel.z}) <= 65504.0f;
			}
		}
	}
	return properties;
}

static DXGI_FORMAT SelectOutputFormat(const TextureCookPolicy& policy, bool bFloatValues, bool bNativeFloat, const PixelProperties& properties)
{
	const auto uncompressed = bFloatValues ? DXGI_FORMAT_R32G32B32A32_FLOAT : DXGI_FORMAT_R8G8B8A8_UNORM;
	const auto hdr = policy.hdrEncoding == TextureHdrEncoding::Bc6h ? DXGI_FORMAT_BC6H_UF16 : DXGI_FORMAT_R32G32B32A32_FLOAT;
	DXGI_FORMAT format = uncompressed;
	switch (policy.textureGroup)
	{
		case TextureGroup::NormalMap:
			format = DXGI_FORMAT_BC5_UNORM;
			break;
		case TextureGroup::Roughness:
		case TextureGroup::Metallic:
		case TextureGroup::AmbientOcclusion:
		case TextureGroup::SubsurfaceStrength:
		case TextureGroup::Transmission:
			format = properties.bIsGray ? (bFloatValues ? DXGI_FORMAT_R32_FLOAT : DXGI_FORMAT_BC4_UNORM) : uncompressed;
			break;
		case TextureGroup::Diffuse:
		case TextureGroup::Emissive:
		case TextureGroup::SubsurfaceColor:
			format = properties.bHasAlpha ? uncompressed : (bFloatValues ? hdr : DXGI_FORMAT_BC1_UNORM);
			break;
		case TextureGroup::HdrColor:
			format = properties.bHasAlpha ? DXGI_FORMAT_R32G32B32A32_FLOAT : hdr;
			break;
		case TextureGroup::Default:
			format = bNativeFloat && !properties.bHasAlpha ? hdr : uncompressed;
			break;
	}
	if (format == DXGI_FORMAT_BC6H_UF16 && !properties.bFitsUnsignedHalf)
	{
		throw Diagnostics::Error("Texture exceeds the finite unsigned-half range required by BC6H.");
	}
	return ApplyOutputIntent(format, policy);
}

// On the processor, BC6H takes minutes for one 4K sky.
static ScratchImage EncodeHdrOnGpu(const ScratchImage& pixels)
{
	Microsoft::WRL::ComPtr<ID3D11Device> device;
	const HRESULT creation = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, nullptr);
	CheckTextureOperation(creation, "create encoding device");

	const auto images = GetImages(pixels);
	const TexMetadata& metadata = pixels.GetMetadata();
	ScratchImage output;
	const auto result = Compress(device.Get(), images.data(), images.size(), metadata, DXGI_FORMAT_BC6H_UF16, TEX_COMPRESS_DEFAULT, TEX_ALPHA_WEIGHT_DEFAULT, output);
	CheckTextureOperation(result, "encode BC6H subresources");
	return output;
}

static ScratchImage EncodeTexture(const ScratchImage& pixels, DXGI_FORMAT format)
{
	if (format == DXGI_FORMAT_BC6H_UF16)
	{
		return EncodeHdrOnGpu(pixels);
	}

	const auto images = GetImages(pixels);
	const TexMetadata& metadata = pixels.GetMetadata();
	ScratchImage output;
	if (!IsCompressed(format))
	{
		const auto result = Convert(images.data(), images.size(), metadata, format, TEX_FILTER_FORCE_NON_WIC, TEX_THRESHOLD_DEFAULT, output);
		CheckTextureOperation(result, "encode output pixels");
		return output;
	}

	const auto flags = IsSRGB(format) ? TEX_COMPRESS_SRGB_OUT : TEX_COMPRESS_DEFAULT;
	const auto result = Compress(images.data(), images.size(), metadata, format, flags, TEX_THRESHOLD_DEFAULT, output);
	CheckTextureOperation(result, "encode BC subresources");
	return output;
}

static bool CanPreserveTextureBlocks(const TextureCookPolicy& policy, DXGI_FORMAT format)
{
	const bool bSuppliedMips = policy.mipPolicy == TextureMipPolicy::PreserveExisting;
	const bool bUnchangedChannels = policy.channelMask == TextureChannelMask::Rgba;
	const bool bSignedNormal = policy.textureGroup == TextureGroup::NormalMap && format == DXGI_FORMAT_BC5_SNORM;
	const bool bDecodeHdr = format == DXGI_FORMAT_BC6H_UF16 && policy.hdrEncoding == TextureHdrEncoding::Rgba32Float;
	const bool bSignedValues = format == DXGI_FORMAT_BC4_SNORM || format == DXGI_FORMAT_BC5_SNORM;
	const bool bLinearSource = format == DXGI_FORMAT_BC6H_UF16 || bSignedValues;
	const bool bDecodeSrgb = !bLinearSource && policy.colorProcessingPolicy == TextureColorProcessingPolicy::SrgbLinearize;
	const bool bUnchangedTransfer = bDecodeSrgb == policy.IsSrgb();
	const DXGI_FORMAT srgbFormat = MakeSRGB(format);
	const bool bOutputIntentSupported = !policy.IsSrgb() || IsSRGB(srgbFormat);
	const bool bPreserveSemantics = !bSignedNormal && !bDecodeHdr;
	const bool bUnchangedEncoding = IsCompressed(format) && bPreserveSemantics;
	return bUnchangedEncoding && bSuppliedMips && bUnchangedChannels && bUnchangedTransfer && bOutputIntentSupported;
}

ScratchImage ProcessTexture(const TextureCookPolicy& policy, ScratchImage source)
{
	const auto sourceFormat = source.GetMetadata().format;
	if (CanPreserveTextureBlocks(policy, sourceFormat))
	{
		const auto outputFormat = ApplyOutputIntent(sourceFormat, policy);
		source.OverrideFormat(outputFormat);
		return source;
	}

	const bool bFloatRgba = sourceFormat == DXGI_FORMAT_R32G32B32A32_FLOAT || sourceFormat == DXGI_FORMAT_R16G16B16A16_FLOAT;
	const bool bNativeFloat = bFloatRgba || sourceFormat == DXGI_FORMAT_BC6H_UF16;
	const bool bSignedValues = sourceFormat == DXGI_FORMAT_BC4_SNORM || sourceFormat == DXGI_FORMAT_BC5_SNORM;
	const bool bFloatValues = bNativeFloat || bSignedValues;
	const bool bGenerateMips = policy.mipPolicy == TextureMipPolicy::Generate;
	if (bGenerateMips && source.GetMetadata().mipLevels > 1)
	{
		source = KeepBaseLevels(source);
	}
	ScratchImage pixels = DecodeWorkingPixels(std::move(source));
	ApplySourcePolicy(GetImages(pixels), policy, sourceFormat, bFloatValues, bNativeFloat);
	if (bGenerateMips)
	{
		pixels = GenerateMips(std::move(pixels), policy.textureGroup);
	}

	const auto properties = PrepareOutputPixels(GetImages(pixels), policy.textureGroup == TextureGroup::NormalMap);
	const DXGI_FORMAT format = SelectOutputFormat(policy, bFloatValues, bNativeFloat, properties);
	return format == DXGI_FORMAT_R32G32B32A32_FLOAT ? std::move(pixels) : EncodeTexture(pixels, format);
}
