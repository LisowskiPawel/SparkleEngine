#include "Processing/TextureProcessor.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <span>
#include <vector>

using namespace DirectX;

namespace TextureProcessing
{
	DXGI_FORMAT ApplyOutputIntent(DXGI_FORMAT format, const TextureCookPolicy& policy)
	{
		const auto output = policy.IsSrgb() ? MakeSRGB(format) : MakeLinear(format);
		if (policy.IsSrgb() && !IsSRGB(output))
		{
			throw Diagnostics::Error("The selected texture encoding cannot represent sRGB output intent.");
		}

		return output;
	}

	std::span<const Image> SelectImages(const ScratchImage& texture, const TexMetadata& metadata, std::vector<Image>& baseImages)
	{
		if (metadata.mipLevels == texture.GetMetadata().mipLevels)
		{
			return {texture.GetImages(), texture.GetImageCount()};
		}
		baseImages.clear();
		baseImages.reserve(metadata.arraySize);
		for (std::size_t item = 0; item < metadata.arraySize; ++item)
		{
			baseImages.push_back(*texture.GetImage(0, item, 0));
		}
		return baseImages;
	}

	TexMetadata SelectMipMetadata(const ScratchImage& texture, bool bBaseOnly)
	{
		TexMetadata metadata = texture.GetMetadata();
		if (bBaseOnly)
		{
			metadata.mipLevels = 1;
		}
		return metadata;
	}

	ScratchImage DecodeWorkingPixels(ScratchImage& source, TextureMipPolicy mipPolicy)
	{
		ScratchImage pixels;
		const auto format = source.GetMetadata().format;
		if (format == DXGI_FORMAT_R32G32B32A32_FLOAT)
		{
			return std::move(source);
		}
		const DXGI_FORMAT linearFormat = MakeLinear(format);
		source.OverrideFormat(linearFormat);
		const auto metadata = SelectMipMetadata(source, mipPolicy != TextureMipPolicy::PreserveExisting);
		std::vector<Image> baseImages;
		const auto images = SelectImages(source, metadata, baseImages);
		if (IsCompressed(format))
		{
			const auto result = Decompress(images.data(), images.size(), metadata, DXGI_FORMAT_R32G32B32A32_FLOAT, pixels);
			CheckTextureOperation(result, "decompress source");
		}
		else
		{
			const auto result = Convert(images.data(), images.size(), metadata, DXGI_FORMAT_R32G32B32A32_FLOAT, TEX_FILTER_FORCE_NON_WIC, TEX_THRESHOLD_DEFAULT, pixels);
			CheckTextureOperation(result, "convert source");
		}
		source.Release();
		return pixels;
	}

	XMVECTOR DecodeBc5Normal(XMVECTOR pixel, bool bSigned)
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

	std::span<XMFLOAT4> WorkingPixelRow(const Image& image, std::size_t row) noexcept
	{
		return {reinterpret_cast<XMFLOAT4*>(image.pixels + row * image.rowPitch), image.width};
	}

	void RequireFinitePixel(XMVECTOR pixel)
	{
		if (XMVector4IsNaN(pixel) || XMVector4IsInfinite(pixel))
		{
			throw Diagnostics::Error("Texture contains non-finite pixel data.");
		}
	}

	void ApplySourcePolicy(std::span<const Image> images, const TextureCookPolicy& policy, DXGI_FORMAT sourceFormat, bool bFloatValues, bool bNativeFloat)
	{
		const bool bDecodeSrgb = !bFloatValues && policy.colorProcessingPolicy == TextureColorProcessingPolicy::SrgbLinearize;
		const bool bExtractChannel = policy.channelMask != TextureChannelMask::Rgba;
		const bool bSignedBc5 = sourceFormat == DXGI_FORMAT_BC5_SNORM;
		const bool bBc5 = sourceFormat == DXGI_FORMAT_BC5_UNORM || bSignedBc5;
		const bool bNormalBc5 = bBc5 && policy.textureGroup == TextureGroup::NormalMap;
		const bool bTransformsPixels = bDecodeSrgb || bExtractChannel || bNormalBc5;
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

	void GenerateMips(ScratchImage& pixels, std::span<const Image> sourceImages, const TexMetadata& sourceMetadata, const TextureCookPolicy& policy)
	{
		if (policy.mipPolicy != TextureMipPolicy::Generate)
		{
			return;
		}
		if (sourceMetadata.width == 1 && sourceMetadata.height == 1)
		{
			return;
		}
		const auto group = policy.textureGroup;
		const bool bDiffuseOrEmissive = group == TextureGroup::Diffuse || group == TextureGroup::Emissive;
		const bool bCubicColor = bDiffuseOrEmissive || group == TextureGroup::SubsurfaceColor;
		const auto filter = bCubicColor ? TEX_FILTER_CUBIC : TEX_FILTER_LINEAR;
		const auto flags = static_cast<TEX_FILTER_FLAGS>(filter | TEX_FILTER_FORCE_NON_WIC | TEX_FILTER_SEPARATE_ALPHA);
		ScratchImage generated;
		const auto result = GenerateMipMaps(sourceImages.data(), sourceImages.size(), sourceMetadata, flags, 0, generated);
		CheckTextureOperation(result, "generate mip chain");
		pixels = std::move(generated);
	}

	struct PixelProperties final
	{
		bool bHasAlpha = false;
		bool bIsGray = true;
		bool bFitsUnsignedHalf = true;
		bool bHasNegativeNormalZ = false;
	};

	PixelProperties PrepareOutputPixels(std::span<const Image> images, bool bNormalMap)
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
					properties.bHasNegativeNormalZ |= pixel.z < 0.5f;
				}
			}
		}
		return properties;
	}

	DXGI_FORMAT SelectOutputFormat(const TextureCookPolicy& policy, bool bFloatValues, bool bNativeFloat, const PixelProperties& properties)
	{
		const auto uncompressed = bFloatValues ? DXGI_FORMAT_R32G32B32A32_FLOAT : DXGI_FORMAT_R8G8B8A8_UNORM;
		const auto hdr = policy.hdrEncoding == TextureHdrEncoding::Bc6h ? DXGI_FORMAT_BC6H_UF16 : DXGI_FORMAT_R32G32B32A32_FLOAT;
		DXGI_FORMAT format = uncompressed;
		switch (policy.textureGroup)
		{
			case TextureGroup::NormalMap:
				format = properties.bHasNegativeNormalZ || policy.IsSrgb() ? DXGI_FORMAT_BC7_UNORM : DXGI_FORMAT_BC5_UNORM;
				break;
			case TextureGroup::Roughness:
			case TextureGroup::Metallic:
			case TextureGroup::AmbientOcclusion:
			case TextureGroup::SubsurfaceStrength:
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

	void ValidateBc6hQuality(std::span<const Image> reference, const ScratchImage& encoded)
	{
		ScratchImage decoded;
		const auto decodeResult = Decompress(encoded.GetImages(), encoded.GetImageCount(), encoded.GetMetadata(), DXGI_FORMAT_R32G32B32A32_FLOAT, decoded);
		CheckTextureOperation(decodeResult, "verify BC6H pixels");
		for (std::size_t index = 0; index < reference.size(); ++index)
		{
			const auto& image = reference[index];
			const auto& result = decoded.GetImages()[index];
			double squaredError = 0;
			bool bExceedsLimit = false;
			for (std::size_t y = 0; y < image.height; ++y)
			{
				const auto expectedRow = WorkingPixelRow(image, y);
				const auto decodedRow = WorkingPixelRow(result, y);
				for (std::size_t x = 0; x < expectedRow.size(); ++x)
				{
					const auto expected = XMVectorMax(XMLoadFloat4(&expectedRow[x]), g_XMZero);
					const auto pixel = XMLoadFloat4(&decodedRow[x]);
					for (std::size_t channel = 0; channel < 3; ++channel)
					{
						const double value = XMVectorGetByIndex(expected, channel);
						const double error = std::fabs(XMVectorGetByIndex(pixel, channel) - value);
						const double limit = value > 1.0 ? value * 0.15 : 0.08;
						bExceedsLimit |= !(error <= limit);
						const double relative = error / std::max(value, 1.0);
						squaredError += relative * relative;
					}
				}
			}
			const double maximumSquaredError = 0.04 * 0.04 * image.width * image.height * 3;
			if (bExceedsLimit || squaredError > maximumSquaredError)
			{
				throw Diagnostics::Error(std::format("BC6H quality limit exceeded at subresource {}. Use rgba32f.", index));
			}
		}
	}

	ScratchImage EncodeTexture(std::span<const Image> images, const TexMetadata& metadata, DXGI_FORMAT format, TextureGroup group)
	{
		ScratchImage output;
		if (!IsCompressed(format))
		{
			const auto result = Convert(images.data(), images.size(), metadata, format, TEX_FILTER_FORCE_NON_WIC, TEX_THRESHOLD_DEFAULT, output);
			CheckTextureOperation(result, "encode output pixels");
			return output;
		}

		auto flags = IsSRGB(format) ? TEX_COMPRESS_SRGB_OUT : TEX_COMPRESS_DEFAULT;
		if (group == TextureGroup::NormalMap)
		{
			flags = static_cast<TEX_COMPRESS_FLAGS>(flags | TEX_COMPRESS_UNIFORM);
		}
		const auto result = Compress(images.data(), images.size(), metadata, format, flags, TEX_THRESHOLD_DEFAULT, output);
		CheckTextureOperation(result, "encode BC subresources");
		if (format == DXGI_FORMAT_BC6H_UF16)
		{
			ValidateBc6hQuality(images, output);
		}

		return output;
	}
}

using namespace TextureProcessing;

void CheckTextureOperation(HRESULT result, std::string_view operation)
{
	if (FAILED(result))
	{
		throw Diagnostics::Error(std::format("Texture {} failed (HRESULT {:#010x}).", operation, static_cast<std::uint32_t>(result)));
	}
}

bool CanPreserveTextureBlocks(const TextureCookPolicy& policy, DXGI_FORMAT format)
{
	const bool bSuppliedMips = policy.mipPolicy != TextureMipPolicy::Generate;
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
		return std::move(source);
	}

	const bool bFloatRgba = sourceFormat == DXGI_FORMAT_R32G32B32A32_FLOAT || sourceFormat == DXGI_FORMAT_R16G16B16A16_FLOAT;
	const bool bNativeFloat = bFloatRgba || sourceFormat == DXGI_FORMAT_BC6H_UF16;
	const bool bSignedValues = sourceFormat == DXGI_FORMAT_BC4_SNORM || sourceFormat == DXGI_FORMAT_BC5_SNORM;
	const bool bFloatValues = bNativeFloat || bSignedValues;
	ScratchImage pixels = DecodeWorkingPixels(source, policy.mipPolicy);
	const auto sourceMetadata = SelectMipMetadata(pixels, policy.mipPolicy != TextureMipPolicy::PreserveExisting);
	std::vector<Image> baseImages;
	const auto sourceImages = SelectImages(pixels, sourceMetadata, baseImages);
	ApplySourcePolicy(sourceImages, policy, sourceFormat, bFloatValues, bNativeFloat);
	GenerateMips(pixels, sourceImages, sourceMetadata, policy);

	const auto outputMetadata = SelectMipMetadata(pixels, policy.mipPolicy == TextureMipPolicy::NoMips);
	const auto outputImages = SelectImages(pixels, outputMetadata, baseImages);
	const auto properties = PrepareOutputPixels(outputImages, policy.textureGroup == TextureGroup::NormalMap);
	const DXGI_FORMAT format = SelectOutputFormat(policy, bFloatValues, bNativeFloat, properties);
	if (format == DXGI_FORMAT_R32G32B32A32_FLOAT)
	{
		return pixels;
	}
	return EncodeTexture(outputImages, outputMetadata, format, policy.textureGroup);
}
