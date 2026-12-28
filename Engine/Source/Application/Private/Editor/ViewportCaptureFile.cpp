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
	return directory / ("Viewport_" + std::to_string(stamp) + ".bmp");
}

// Saves beside the final path first, so a cancelled or failed capture never leaves a partial bitmap behind.
static void SaveBitmap(SDL_Surface& surface, const std::filesystem::path& path, std::stop_token stop)
{
	const std::filesystem::path temporary = Files::BuildTemporaryPath(path, ".capture.pending");
	const std::string temporaryName = Strings::ToNarrow(temporary.native());
	try
	{
		if (!SDL_SaveBMP(&surface, temporaryName.c_str()))
		{
			throw Diagnostics::Error(SDL_GetError());
		}
		if (stop.stop_requested())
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
		if (stop.stop_requested())
		{
			return ConsoleOutputRecord::Error("Viewport capture cancelled.");
		}
	}

	RhiTextureReadbackResult readback = image.get();
	if (!readback.bSucceeded)
	{
		return ConsoleOutputRecord::Error(std::move(readback.FailureReason));
	}
	if (readback.Format != PixelFormat::R8G8B8A8_UNorm)
	{
		return ConsoleOutputRecord::Error("Viewport capture requires an RGBA8 output.");
	}

	const int width = static_cast<int>(readback.Width);
	const int height = static_cast<int>(readback.Height);
	const int rowPitch = static_cast<int>(readback.RowPitch);
	SDL_Surface* pixels = SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_RGBA32, readback.Pixels.data(), rowPitch);
	const std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(pixels, SDL_DestroySurface);
	if (!surface)
	{
		return ConsoleOutputRecord::Error(SDL_GetError());
	}

	try
	{
		const std::filesystem::path path = MakeCapturePath();
		SaveBitmap(*surface, path, stop);
		return ConsoleOutputRecord::Success("Viewport captured: " + Strings::ToNarrow(path.native()));
	}
	catch (const std::exception& error)
	{
		return ConsoleOutputRecord::Error(error.what());
	}
}
