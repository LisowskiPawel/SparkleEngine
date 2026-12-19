#include "Editor/Capture/ViewportCaptureWriter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_surface.h>
#include <memory>
#include <span>
#include <utility>

namespace ViewportCaptureWriter
{
	static SDL_Surface* CreateCaptureSurface(ViewportCaptureReadback& readback)
	{
		const auto storageBytes = std::uint64_t{readback.RowPitch} * readback.Height;
		const bool bNonempty = readback.Width != 0 && readback.Height != 0;
		const bool bNativeSize = bNonempty && std::in_range<int>(storageBytes);
		const bool bCompleteRows = readback.RowPitch >= std::uint64_t{readback.Width} * 4 && readback.Pixels.size() >= storageBytes;
		const bool bValidStorage = bCompleteRows && readback.Format == PixelFormat::R8G8B8A8_UNorm;
		if (!bNativeSize || !bValidStorage)
		{
			throw Diagnostics::Error("Viewport capture must contain complete RGBA8 rows.");
		}

		return SDL_CreateSurfaceFrom(static_cast<int>(readback.Width), static_cast<int>(readback.Height), SDL_PIXELFORMAT_RGBA32, readback.Pixels.data(), static_cast<int>(readback.RowPitch));
	}

	using CaptureStream = std::unique_ptr<SDL_IOStream, decltype(&SDL_CloseIO)>;

	static CaptureStream EncodeCapture(ViewportCaptureReadback& readback)
	{
		std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(CreateCaptureSurface(readback), SDL_DestroySurface);
		CaptureStream bmp(SDL_IOFromDynamicMem(), SDL_CloseIO);
		const bool bCanEncode = surface && bmp;
		if (!bCanEncode || !SDL_SaveBMP_IO(surface.get(), bmp.get(), false))
		{
			throw Diagnostics::Error(SDL_GetError());
		}
		return bmp;
	}

	static std::span<const std::byte> ReadEncodedCapture(SDL_IOStream* bmp)
	{
		const auto properties = SDL_GetIOProperties(bmp);
		const auto* pixels = static_cast<const std::byte*>(SDL_GetPointerProperty(properties, SDL_PROP_IOSTREAM_DYNAMIC_MEMORY_POINTER, nullptr));
		const auto bytes = SDL_GetIOSize(bmp);
		if (!pixels || bytes <= 0)
		{
			throw Diagnostics::Error("Could not read the encoded viewport BMP.");
		}
		return {pixels, static_cast<std::size_t>(bytes)};
	}

	ConsoleOutputRecord Write(ViewportCaptureReadback readback, std::filesystem::path path, std::stop_token stop)
	{
		const ConsoleOutputRecord cancelled{ConsoleCommandSeverity::Error, "Viewport capture cancelled."};
		if (stop.stop_requested())
		{
			return cancelled;
		}

		const auto bmp = EncodeCapture(readback);
		const auto pixels = ReadEncodedCapture(bmp.get());
		if (stop.stop_requested())
		{
			return cancelled;
		}

		std::string failure;
		if (!Files::TryWriteAllBytesAtomic(path, pixels, failure))
		{
			return {ConsoleCommandSeverity::Error, std::move(failure)};
		}
		return {ConsoleCommandSeverity::Info, "Viewport captured: " + Strings::ToNarrow(path.wstring())};
	}
}
