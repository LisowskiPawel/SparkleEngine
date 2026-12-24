#include "Editor/EditorOperations.h"

#include "Assets/Public/Workspace/ProductUserStatePaths.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Editor/Public/UI.h"
#include "Renderer.h"
#include "RHI/Public/Capture/RhiCaptureService.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_surface.h>
#include <chrono>
#include <exception>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>

static ConsoleOutputRecord WriteViewportCapture(RhiCaptureReadback readback, std::stop_token stop)
{
	const bool bCancelled = stop.stop_requested();
	if (bCancelled || !readback.Result)
	{
		return ConsoleOutputRecord::Error(bCancelled ? "Viewport capture cancelled." : std::move(readback.Result.FailureReason));
	}

	const auto storageBytes = std::uint64_t{readback.RowPitch} * readback.Height;
	const bool bNonempty = readback.Width != 0 && readback.Height != 0;
	const bool bNativeSize = bNonempty && std::in_range<int>(storageBytes);
	const bool bCompleteRows = readback.RowPitch >= std::uint64_t{readback.Width} * 4 && readback.Pixels.size() >= storageBytes;
	const bool bValidStorage = bCompleteRows && readback.Format == PixelFormat::R8G8B8A8_UNorm;
	if (!bNativeSize || !bValidStorage)
	{
		return ConsoleOutputRecord::Error("Viewport capture must contain complete RGBA8 rows.");
	}

	std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(
	    SDL_CreateSurfaceFrom(static_cast<int>(readback.Width), static_cast<int>(readback.Height), SDL_PIXELFORMAT_RGBA32, readback.Pixels.data(), static_cast<int>(readback.RowPitch)),
	    SDL_DestroySurface);

	if (!surface)
	{
		return ConsoleOutputRecord::Error(SDL_GetError());
	}

	const auto& root = Filesystem::GetProductUserStatePaths().CapturesRoot;
	const auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
	const auto path = root / ("Viewport_" + std::to_string(stamp) + ".bmp");
	std::filesystem::create_directories(root);
	const auto temporary = Files::BuildTemporaryPath(path, ".capture.pending");
	const auto filename = Strings::ToNarrow(temporary.native());
	const bool bEncoded = SDL_SaveBMP(surface.get(), filename.c_str());
	std::string failure = bEncoded ? "Viewport capture cancelled." : SDL_GetError();
	const bool bCanPublish = bEncoded && !stop.stop_requested();
	if (bCanPublish && Files::TryFinalizeTemporaryFile(temporary, path, failure))
	{
		return ConsoleOutputRecord::Success("Viewport captured: " + Strings::ToNarrow(path.native()));
	}

	Files::CleanupTemporaryFile(temporary);
	return ConsoleOutputRecord::Error(std::move(failure));
}

static std::optional<ConsoleOutputRecord> TakeCompletedResult(std::future<ConsoleOutputRecord>& work) try
{
	const bool bReady = work.valid() && work.wait_for(std::chrono::seconds::zero()) == std::future_status::ready;
	return bReady ? std::optional{work.get()} : std::nullopt;
}
catch (const std::exception& error)
{
	return ConsoleOutputRecord::Error(error.what());
}
catch (...)
{
	return ConsoleOutputRecord::Error("Editor operation failed with an unknown exception.");
}

EditorOperations::EditorOperations(EditorShaderCompileAction compile) noexcept :
    m_compile(std::move(compile))
{
}

EditorOperations::~EditorOperations()
{
	Cancel();
}

void EditorOperations::RequestCapture(Renderer& renderer, UI& ui) try
{
	if (m_capture.valid())
	{
		ui.AppendConsoleOutput(ConsoleOutputRecord::Error("Viewport capture is already in progress."), true);
		return;
	}
	m_capture = std::async(std::launch::async, [readback = renderer.RequestViewportCapture(), stop = m_stop.get_token()]() mutable { return WriteViewportCapture(readback.get(), stop); });
}
catch (const std::exception& error)
{
	ui.AppendConsoleOutput(ConsoleOutputRecord::Error(error.what()), true);
}

ConsoleOutputRecord EditorOperations::RecompileShaders(bool bGenerateSymbols) try
{
	if (m_shaders.valid())
	{
		return ConsoleOutputRecord::Error("Shader compilation is already running.");
	}
	m_shaders = std::async(std::launch::async, std::cref(m_compile), bGenerateSymbols, m_stop.get_token());
	return ConsoleOutputRecord::Success();
}
catch (const std::exception& error)
{
	return ConsoleOutputRecord::Error(error.what());
}

void EditorOperations::PublishCompletedWork(Renderer& renderer, UI& ui)
{
	if (auto capture = TakeCompletedResult(m_capture))
	{
		ui.AppendConsoleOutput(std::move(*capture), true);
	}
	PublishShaders(renderer, ui);
}

void EditorOperations::PublishShaders(Renderer& renderer, UI& ui)
{
	auto result = TakeCompletedResult(m_shaders);
	const bool bCooked = result && !result->IsError();
	const bool bReloadRequested = ui.ConsumeShaderReloadRequest();
	if (bCooked || bReloadRequested)
	{
		try
		{
			renderer.ReloadShaders();
			if (bCooked)
			{
				result->Text += " Cooked shaders reloaded.";
			}
		}
		catch (const std::exception& error)
		{
			ui.AppendConsoleOutput(ConsoleOutputRecord::Error(error.what()), true);
			if (bCooked)
			{
				return;
			}
		}
	}
	if (result)
	{
		const bool bShowConsole = result->IsError();
		ui.AppendConsoleOutput(std::move(*result), bShowConsole);
	}
}

void EditorOperations::Cancel() noexcept
{
	m_stop.request_stop();
}
