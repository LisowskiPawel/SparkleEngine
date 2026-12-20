#include "Editor/Capture/ViewportCaptureWriter.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "RHI/Public/Capture/RhiCaptureService.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_surface.h>
#include <memory>
#include <utility>

namespace ViewportCaptureWriter
{
	static SDL_Surface* CreateCaptureSurface(RhiCaptureReadback& readback)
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

	ConsoleOutputRecord Write(RhiCaptureReadback readback, std::filesystem::path path, std::stop_token stop)
	{
		const ConsoleOutputRecord cancelled{ConsoleCommandSeverity::Error, "Viewport capture cancelled."};
		if (stop.stop_requested())
		{
			return cancelled;
		}

		std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(CreateCaptureSurface(readback), SDL_DestroySurface);
		if (!surface)
		{
			throw Diagnostics::Error(SDL_GetError());
		}

		std::filesystem::create_directories(path.parent_path().empty() ? std::filesystem::path(".") : path.parent_path());
		const auto temporary = Files::BuildTemporaryPath(path, ".capture.pending");
		const auto filename = Strings::ToNarrow(temporary.native());
		const bool bEncoded = SDL_SaveBMP(surface.get(), filename.c_str());
		std::string failure;
		if (!bEncoded)
		{
			failure = SDL_GetError();
		}
		else if (!stop.stop_requested() && Files::TryFinalizeTemporaryFile(temporary, path, failure))
		{
			return {ConsoleCommandSeverity::Info, "Viewport captured: " + Strings::ToNarrow(path.native())};
		}

		Files::CleanupTemporaryFile(temporary);
		return failure.empty() ? cancelled : ConsoleOutputRecord{ConsoleCommandSeverity::Error, std::move(failure)};
	}
}
