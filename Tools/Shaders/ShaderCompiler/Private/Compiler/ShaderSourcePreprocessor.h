#pragma once

#include "Contracts/ShaderContractCatalog.h"

#include <deque>
#include <map>
#include <string>
#include <vector>

struct PreparedShaderSource final
{
	std::string Text;
	std::vector<std::string> VirtualDependencies;
};

// Every shader in one cook reads the same captured text for a virtual path.
class ShaderSourceSnapshot final
{
public:
	const PreparedShaderSource& Prepare(const ShaderContract& shader);
	void VerifyCurrent() const;

	const auto& GetFiles() const noexcept { return m_files; }

private:
	std::map<std::string, std::string, std::less<>> m_files;
	// Jobs borrow the prepared source through compilation and publication.
	std::deque<PreparedShaderSource> m_preparedSources;
};
