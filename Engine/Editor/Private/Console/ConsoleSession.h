#pragma once

#include "Console/ConsoleCommands.h"
#include "Console/ConsoleHistoryBuffer.h"
#include "Core/Public/Console/ConsoleOutput.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

class ConsoleSession final
{
public:
	explicit ConsoleSession(ConsoleCommandActions actions);
	void SetShaderCompileHandler(std::function<ConsoleCommandResult(bool)> handler);

	bool CanCompileShaders() const noexcept { return static_cast<bool>(m_actions.CompileShaders); }

	void CompileShaders(bool bGenerateSymbols);

	ConsoleSession(const ConsoleSession&) = delete;
	ConsoleSession& operator=(const ConsoleSession&) = delete;
	ConsoleSession(ConsoleSession&&) = delete;
	ConsoleSession& operator=(ConsoleSession&&) = delete;

	void SubmitLine(std::string_view line);

	void Append(ConsoleOutputRecord record);
	void ClearOutput() noexcept;

	std::optional<std::string> NavigateHistoryPrevious(std::string_view currentLine);
	std::optional<std::string> NavigateHistoryNext();

	const std::vector<ConsoleOutputRecord>& GetOutputRecords() const noexcept { return m_outputRecords; }

private:
	void AddOutput(ConsoleCommandSeverity severity, std::string text);
	void AppendResult(ConsoleCommandResult result);

	static constexpr std::size_t kMaxOutputRecords = 512;

	ConsoleCommandActions m_actions;
	ConsoleHistoryBuffer m_history;
	std::vector<ConsoleOutputRecord> m_outputRecords;
};
