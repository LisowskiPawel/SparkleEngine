// Keeps the shader sources of one cook consistent: every compile sees the same text for a file.

#pragma once

#include <map>
#include <mutex>
#include <string>
#include <string_view>

// Compiles may read concurrently.
class ShaderSourceSnapshot final
{
public:
	const std::string& Read(std::string_view virtualPath);
	void VerifyCurrent() const;

	// Valid once the compiles that read from this snapshot have settled.
	const std::map<std::string, std::string, std::less<>>& GetFiles() const noexcept { return m_files; }

private:
	std::map<std::string, std::string, std::less<>> m_files;
	std::mutex m_mutex;
};
