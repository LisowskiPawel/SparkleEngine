#pragma once

#include "EditorShaderCompileAction.h"
#include <memory>
#include <optional>
#include <stop_token>

struct enkiTaskScheduler;

class Renderer;

class EditorShaderCompileOperation final
{
public:
	EditorShaderCompileOperation(enkiTaskScheduler* io, std::stop_token stop, EditorShaderCompileAction compile) noexcept;
	~EditorShaderCompileOperation();
	void Shutdown() noexcept;
	ConsoleCommandResult Request(bool bGenerateSymbols);
	std::optional<ConsoleCommandResult> Update(Renderer& renderer);

private:
	const EditorShaderCompileAction m_compile;
	struct Compile;
	void PrepareNativeWork(Compile& compile);
	static void CompileShaders(void* argument) noexcept;
	enkiTaskScheduler* m_io;
	std::stop_token m_stop;
	std::unique_ptr<Compile> m_operation;
};
