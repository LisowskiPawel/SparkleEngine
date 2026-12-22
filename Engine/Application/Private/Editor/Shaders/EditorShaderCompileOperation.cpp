#include "Editor/Shaders/EditorShaderCompileOperation.h"

#include "Renderer.h"

#include <chrono>
#include <exception>
#include <utility>

EditorShaderCompileOperation::EditorShaderCompileOperation(EditorShaderCompileAction compile, std::stop_token stop) noexcept :
	m_compile(std::move(compile)),
	m_stop(stop)
{
}

ConsoleOutputRecord EditorShaderCompileOperation::Request(bool bGenerateSymbols)
{
	if (m_result.valid())
	{
		return ConsoleOutputRecord::Error("Shader compilation is already running.");
	}
	try
	{
		m_result = std::async(
			std::launch::async,
			[&compile = m_compile, stop = m_stop, bGenerateSymbols]()
			{
				if (stop.stop_requested())
				{
					return ConsoleOutputRecord::Error("Shader compilation cancelled.");
				}
				auto result = compile(bGenerateSymbols, stop);
				return stop.stop_requested() ? ConsoleOutputRecord::Error("Shader compilation cancelled.") : std::move(result);
			});
	}
	catch (const std::exception& error)
	{
		return ConsoleOutputRecord::Error(error.what());
	}
	return ConsoleOutputRecord::Success();
}

std::optional<ConsoleOutputRecord> EditorShaderCompileOperation::Update(Renderer& renderer)
{
	const bool bComplete = m_result.valid() && m_result.wait_for(std::chrono::seconds::zero()) == std::future_status::ready;
	if (!bComplete)
	{
		return std::nullopt;
	}

	try
	{
		auto result = m_result.get();
		if (!result.IsError())
		{
			renderer.ReloadShaders();
			result.Text += " Cooked shaders reloaded.";
		}
		return result;
	}
	catch (const std::exception& error)
	{
		return ConsoleOutputRecord::Error(error.what());
	}
	catch (...)
	{
		return ConsoleOutputRecord::Error("Unknown shader compile or reload failure.");
	}
}
