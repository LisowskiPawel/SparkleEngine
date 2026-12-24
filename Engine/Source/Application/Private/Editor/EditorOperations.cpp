#include "Editor/EditorOperations.h"

#include "Assets/Public/Workspace/ProductUserStatePaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Editor/Public/EditorUi.h"
#include "Renderer/Public/Renderer.h"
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

	if (readback.Format != PixelFormat::R8G8B8A8_UNorm)
	{
		return ConsoleOutputRecord::Error("Viewport capture requires an RGBA8 output.");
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
	try
	{
		if (!SDL_SaveBMP(surface.get(), filename.c_str()))
		{
			throw Diagnostics::Error(SDL_GetError());
		}
		if (stop.stop_requested())
		{
			throw Diagnostics::Error("Viewport capture cancelled.");
		}
		Files::PublishTemporaryFile(temporary, path);
		return ConsoleOutputRecord::Success("Viewport captured: " + Strings::ToNarrow(path.native()));
	}
	catch (const Diagnostics::Error& error)
	{
		Files::CleanupTemporaryFile(temporary);
		return ConsoleOutputRecord::Error(error.what());
	}
}

static std::optional<ConsoleOutputRecord> TakeCompletedResult(std::future<ConsoleOutputRecord>& work)
try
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

void EditorOperations::RequestCapture(Renderer& renderer, EditorUi& ui)
try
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

ConsoleOutputRecord EditorOperations::RecompileShaders(bool bGenerateSymbols)
try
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

static bool TryReloadShaders(Renderer& renderer, EditorUi& ui)
try
{
	renderer.ReloadShaders();
	return true;
}
catch (const std::exception& error)
{
	ui.AppendConsoleOutput(ConsoleOutputRecord::Error(error.what()), true);
	return false;
}

void EditorOperations::PublishCompletedWork(Renderer& renderer, EditorUi& ui)
{
	if (auto capture = TakeCompletedResult(m_capture))
	{
		ui.AppendConsoleOutput(std::move(*capture), true);
	}
	if (ui.ConsumeShaderReloadRequest())
	{
		TryReloadShaders(renderer, ui);
	}

	auto shaders = TakeCompletedResult(m_shaders);
	if (!shaders)
	{
		return;
	}
	if (shaders->IsError())
	{
		ui.AppendConsoleOutput(std::move(*shaders), true);
	}
	else if (TryReloadShaders(renderer, ui))
	{
		shaders->Text += " Cooked shaders reloaded.";
		ui.AppendConsoleOutput(std::move(*shaders));
	}
}

void EditorOperations::Cancel() noexcept
{
	m_stop.request_stop();
}
