#include "PCH.h"
#include "Editor/Shaders/EditorShaderCompileOperation.h"

#include "Core/Public/Console/ConsoleOutput.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Renderer.h"
#include <TaskScheduler_c.h>
#include <chrono>
#include <exception>
#include <future>
#include <new>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_editorShaderLogger, "Application.ShaderCompile");

struct EditorShaderCompileOperation::Compile final
{
	const EditorShaderCompileAction& Action;
	bool bGenerateSymbols;
	std::stop_token Stop;
	ConsoleCommandResult Result;
	enkiPinnedTask* Task = nullptr;
	std::future<void> Completion;
};

EditorShaderCompileOperation::EditorShaderCompileOperation(enkiTaskScheduler* io, std::stop_token stop, EditorShaderCompileAction compile) noexcept :
    m_compile(std::move(compile)),
    m_io(io),
    m_stop(stop)
{
}

EditorShaderCompileOperation::~EditorShaderCompileOperation()
{
	if (m_operation)
	{
		Diagnostics::Fatal(g_editorShaderLogger, __FILE__, __LINE__, "Shader compile work must be consumed or explicitly shut down before owner destruction.");
	}
}

void EditorShaderCompileOperation::Shutdown() noexcept
{
	if (!m_operation)
	{
		return;
	}
	if (m_operation->Task)
	{
		enkiWaitForPinnedTask(m_io, m_operation->Task);
		enkiDeletePinnedTask(m_io, m_operation->Task);
	}
	else
	{
		m_operation->Completion.wait();
	}
	m_operation.reset();
}

void EditorShaderCompileOperation::CompileShaders(void* argument) noexcept
{
	auto& compile = *static_cast<Compile*>(argument);
	try
	{
		if (!compile.Stop.stop_requested())
		{
			compile.Result = compile.Action(compile.bGenerateSymbols, compile.Stop);
		}
		if (compile.Stop.stop_requested())
		{
			compile.Result = ConsoleCommandResult::Error("Shader compilation cancelled.");
		}
	}
	catch (const std::exception& error)
	{
		compile.Result = ConsoleCommandResult::Error(error.what());
	}
	catch (...)
	{
		compile.Result = ConsoleCommandResult::Error("Unknown shader compilation failure.");
	}
}

ConsoleCommandResult EditorShaderCompileOperation::Request(bool bGenerateSymbols)
{
	if (m_operation)
	{
		return ConsoleCommandResult::Error("Shader compilation is already running.");
	}
	if (m_stop.stop_requested())
	{
		return ConsoleCommandResult::Error("Shader compilation owner is closed.");
	}
	try
	{
		auto compile = std::make_unique<Compile>(m_compile, bGenerateSymbols, m_stop);
		PrepareNativeWork(*compile);
		if (!compile->Task)
		{
			compile->Completion = std::async(std::launch::async, CompileShaders, compile.get());
		}
		m_operation = std::move(compile);
		if (m_operation->Task)
		{
			enkiAddPinnedTask(m_io, m_operation->Task);
		}
	}
	catch (const std::exception& error)
	{
		return ConsoleCommandResult::Error(error.what());
	}
	return ConsoleCommandResult::Success();
}

std::optional<ConsoleCommandResult> EditorShaderCompileOperation::Update(Renderer& renderer)
{
	if (!m_operation)
	{
		return std::nullopt;
	}
	const bool bComplete = m_operation->Task ? enkiIsPinnedTaskComplete(m_io, m_operation->Task) : m_operation->Completion.wait_for(std::chrono::seconds::zero()) == std::future_status::ready;
	if (!bComplete)
	{
		return std::nullopt;
	}

	auto result = std::move(m_operation->Result);
	if (m_operation->Task)
	{
		enkiDeletePinnedTask(m_io, m_operation->Task);
	}
	m_operation.reset();
	if (result.bSucceeded)
	{
		try
		{
			renderer.ReloadShaders();
			result.Message += " Cooked shaders reloaded.";
		}
		catch (const std::exception& error)
		{
			return ConsoleCommandResult::Error("Shader reload failed: " + std::string(error.what()));
		}
	}
	return result;
}

void EditorShaderCompileOperation::PrepareNativeWork(Compile& compile)
{
	if (!m_io)
	{
		return;
	}

	const auto config = enkiGetTaskSchedulerConfig(m_io);
	const auto worker = config.numExternalTaskThreads + 1 + 2 % config.numTaskThreadsToCreate;
	compile.Task = enkiCreatePinnedTask(m_io, CompileShaders, worker);
	if (!compile.Task)
	{
		throw std::bad_alloc();
	}
	enkiSetArgsPinnedTask(compile.Task, &compile);
}
