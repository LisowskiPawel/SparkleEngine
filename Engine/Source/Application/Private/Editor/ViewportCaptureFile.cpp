// Saves a captured viewport image to the user's captures folder.

#include "Editor/ViewportCaptureFile.h"

#include "Assets/Public/Workspace/UserStatePaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_surface.h>
#include <chrono>
#include <exception>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>

static std::filesystem::path MakeCapturePath()
{
	const std::filesystem::path directory = Filesystem::GetUserStateRootPath() / "Captures";
	std::filesystem::create_directories(directory);

	const std::chrono::system_clock::rep stamp = std::chrono::system_clock::now().time_since_epoch().count();
	const auto capturePath = directory / ("Viewport_" + std::to_string(stamp) + ".bmp");
	return capturePath;
}

// Saves beside the final path first, so a cancelled or failed capture never leaves a partial bitmap behind.
static void SaveBitmap(SDL_Surface& surface, const std::filesystem::path& path, std::stop_token stop)
{
	const std::filesystem::path temporary = Files::BuildTemporaryPath(path, ".capture.pending");
	const auto& nativeTemporary = temporary.native();
	const std::string temporaryName = Strings::ToNarrow(nativeTemporary);

	try
	{
		auto* const temporaryNameText = temporaryName.c_str();
		const bool bSDLSaveBMP = SDL_SaveBMP(&surface, temporaryNameText);
		if (!bSDLSaveBMP)
		{
			const auto sdlError = SDL_GetError();
			throw Diagnostics::Error(sdlError);
		}

		const bool bStopRequested = stop.stop_requested();
		if (bStopRequested)
		{
			throw Diagnostics::Error("Viewport capture cancelled.");
		}

		Files::MoveReplacing(temporary, path);
	}
	catch (...)
	{
		Files::CleanupTemporaryFile(temporary);
		throw;
	}
}

ConsoleOutputRecord WriteViewportCaptureFile(std::future<RhiTextureReadbackResult> image, std::stop_token stop)
{
	// An editor that is closing renders no further frame, so the image may never arrive.
	while (image.wait_for(std::chrono::milliseconds(10)) != std::future_status::ready)
	{
		const bool bStopRequested = stop.stop_requested();
		if (bStopRequested)
		{
			auto writeViewportCaptureFile = ConsoleOutputRecord::Error("Viewport capture cancelled.");
			return writeViewportCaptureFile;
		}
	}

	RhiTextureReadbackResult readback = image.get();
	if (!readback.bSucceeded)
	{
		auto writeViewportCaptureFile = ConsoleOutputRecord::Error(std::move(readback.FailureReason));
		return writeViewportCaptureFile;
	}

	const bool bNotR8G8B8A8UNorm = readback.Format != PixelFormat::R8G8B8A8_UNorm;
	if (bNotR8G8B8A8UNorm)
	{
		auto writeViewportCaptureFile = ConsoleOutputRecord::Error("Viewport capture requires an RGBA8 output.");
		return writeViewportCaptureFile;
	}

	const int width = static_cast<int>(readback.Width);
	const int height = static_cast<int>(readback.Height);
	const int rowPitch = static_cast<int>(readback.RowPitch);
	auto* const pixelsData = readback.Pixels.data();
	SDL_Surface* pixels = SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_RGBA32, pixelsData, rowPitch);
	const std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(pixels, SDL_DestroySurface);
	const bool bHasSurface = static_cast<bool>(surface);
	if (!bHasSurface)
	{
		const auto sdlError = SDL_GetError();
		auto writeViewportCaptureFile = ConsoleOutputRecord::Error(sdlError);
		return writeViewportCaptureFile;
	}

	try
	{
		const std::filesystem::path path = MakeCapturePath();
		SaveBitmap(*surface, path, stop);

		const auto& nativePath = path.native();
		auto writeViewportCaptureFile = ConsoleOutputRecord::Success("Viewport captured: " + Strings::ToNarrow(nativePath));
		return writeViewportCaptureFile;
	}
	catch (const std::exception& error)
	{
		const char* reason = error.what();
		auto writeViewportCaptureFile = ConsoleOutputRecord::Error(reason);
		return writeViewportCaptureFile;
	}
}
