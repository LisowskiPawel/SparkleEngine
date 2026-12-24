#pragma once

#include <map>
#include <mutex>
#include <string>
#include <string_view>

// Every shader in one cook reads the same captured text for a virtual path. Compiles may read concurrently.
class ShaderSourceSnapshot final
{
public:
	const std::string& Read(std::string_view virtualPath);
	void VerifyCurrent() const;

	// Valid once the compiles that read from this snapshot have settled.
	const auto& GetFiles() const noexcept { return m_files; }

private:
	std::map<std::string, std::string, std::less<>> m_files;
	std::mutex m_mutex;
};
