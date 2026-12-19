#pragma once

#include "Console/ConsoleCommands.h"
#include "Console/ConsoleHistoryBuffer.h"
#include "Editor/Public/Console/ConsoleOutput.h"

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

	ConsoleHistoryBuffer& GetHistory() noexcept { return m_history; }

	const std::vector<ConsoleOutputRecord>& GetOutputRecords() const noexcept { return m_outputRecords; }

private:
	void AppendResult(ConsoleCommandResult result);

	static constexpr std::size_t kMaxOutputRecords = 512;

	ConsoleCommandActions m_actions;
	ConsoleHistoryBuffer m_history;
	std::vector<ConsoleOutputRecord> m_outputRecords;
};
