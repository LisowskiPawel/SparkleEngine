#include "PCH.h"

#include "Editor/Capture/ImageEncoding.h"

#include <cstring>
#include <limits>
#include <utility>

#pragma pack(push, 1)

struct BmpFileHeader final
{
	std::uint16_t Type = 0x4D42;
	std::uint32_t Size = 0;
	std::uint16_t Reserved1 = 0;
	std::uint16_t Reserved2 = 0;
	std::uint32_t OffBits = 54;
};

struct BmpInfoHeader final
{
	std::uint32_t Size = sizeof(BmpInfoHeader);
	std::int32_t Width = 0;
	std::int32_t Height = 0;
	std::uint16_t Planes = 1;
	std::uint16_t BitCount = 32;
	std::uint32_t Compression = 0;
	std::uint32_t SizeImage = 0;
	std::int32_t XPelsPerMeter = 2835;
	std::int32_t YPelsPerMeter = 2835;
	std::uint32_t ClrUsed = 0;
	std::uint32_t ClrImportant = 0;
};

#pragma pack(pop)

bool ImageEncoding::EncodeBmp(const ImageBufferView& image, std::vector<std::byte>& encodedBytes, std::string& errorMessage)
{
	constexpr std::uint32_t bytesPerPixel = 4u;
	const std::uint64_t minimumRowPitch = static_cast<std::uint64_t>(image.Width) * bytesPerPixel;
	const std::uint64_t requiredBytes = static_cast<std::uint64_t>(image.RowPitch) * image.Height;
	const bool bEmptyExtent = image.Width == 0u || image.Height == 0u;
	const bool bIncompleteStorage = image.RowPitch < minimumRowPitch || image.Pixels.size() < requiredBytes;
	const bool bInvalidLayout = bEmptyExtent || bIncompleteStorage;

	if (image.Format != PixelFormat::R8G8B8A8_UNorm || bInvalidLayout)
	{
		errorMessage = "Image cannot be encoded as BMP.";
		return false;
	}

	BmpFileHeader fileHeader;
	BmpInfoHeader infoHeader;
	const std::size_t headerBytes = sizeof(fileHeader) + sizeof(infoHeader);
	const std::size_t outputRowPitch = static_cast<std::size_t>(image.Width) * bytesPerPixel;
	const std::size_t maximumPixelBytes = (std::numeric_limits<std::uint32_t>::max)() - headerBytes;
	if (outputRowPitch > maximumPixelBytes / image.Height)
	{
		errorMessage = "Image storage exceeds the BMP format limit.";
		return false;
	}

	const std::size_t outputPixelBytes = outputRowPitch * image.Height;
	std::vector<std::byte> output(headerBytes + outputPixelBytes);
	std::byte* const outputPixels = output.data() + headerBytes;
	for (std::uint32_t y = 0; y < image.Height; ++y)
	{
		const std::byte* sourceRow = image.Pixels.data() + static_cast<std::size_t>(image.RowPitch) * y;
		std::byte* outputRow = outputPixels + outputRowPitch * y;
		for (std::uint32_t x = 0; x < image.Width; ++x)
		{
			const std::byte* sourcePixel = sourceRow + static_cast<std::size_t>(x) * bytesPerPixel;
			std::byte* outputPixel = outputRow + static_cast<std::size_t>(x) * bytesPerPixel;
			outputPixel[0] = sourcePixel[2];
			outputPixel[1] = sourcePixel[1];
			outputPixel[2] = sourcePixel[0];
			outputPixel[3] = sourcePixel[3];
		}
	}

	infoHeader.Width = static_cast<std::int32_t>(image.Width);
	infoHeader.Height = -static_cast<std::int32_t>(image.Height);
	infoHeader.SizeImage = static_cast<std::uint32_t>(outputPixelBytes);
	fileHeader.Size = fileHeader.OffBits + infoHeader.SizeImage;
	std::byte* destination = output.data();
	std::memcpy(destination, &fileHeader, sizeof(fileHeader));
	destination += sizeof(fileHeader);
	std::memcpy(destination, &infoHeader, sizeof(infoHeader));
	encodedBytes = std::move(output);
	errorMessage.clear();
	return true;
}
