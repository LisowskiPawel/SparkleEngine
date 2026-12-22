#pragma once

#include "Console/ConsoleCommands.h"
#include "Console/ConsoleHistoryBuffer.h"
#include "Editor/Public/Console/ConsoleOutput.h"

#include <string_view>
#include <deque>

class ConsoleSession final
{
public:
	explicit ConsoleSession(ConsoleCommandActions actions);

	bool CanCompileShaders() const noexcept { return static_cast<bool>(m_actions.CompileShaders); }

	void CompileShaders(bool bGenerateSymbols);

	ConsoleSession(const ConsoleSession&) = delete;
	ConsoleSession& operator=(const ConsoleSession&) = delete;

	void SubmitLine(std::string_view line);

	void Append(ConsoleOutputRecord record);
	void ClearOutput() noexcept;

	ConsoleHistoryBuffer& GetHistory() noexcept { return m_history; }

	const std::deque<ConsoleOutputRecord>& GetOutputRecords() const noexcept { return m_outputRecords; }

private:
	void AppendResult(ConsoleOutputRecord result);

	static constexpr std::size_t kMaxOutputRecords = 512;

	ConsoleCommandActions m_actions;
	ConsoleHistoryBuffer m_history;
	std::deque<ConsoleOutputRecord> m_outputRecords;
};
