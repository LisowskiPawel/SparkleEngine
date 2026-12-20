#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <deque>

class ConsoleHistoryBuffer final
{
public:
	void Add(std::string_view line);

	std::optional<std::string_view> Navigate(bool bPrevious, std::string_view currentLine);

private:
	static constexpr std::size_t kMaxEntries = 128;

	std::deque<std::string> m_entries;
	std::string m_pendingLine;
	std::size_t m_navigationIndex = 0;
};
