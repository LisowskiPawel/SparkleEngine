#pragma once

#include "Compiler/ShaderCompileRequest.h"

#include <deque>
#include <map>
#include <string>
#include <vector>

struct PreparedShaderSource final
{
	std::string Text;
	std::vector<std::string> VirtualDependencies;
	std::uint64_t ContentHash = 0;
	std::uint64_t DependencyClosureHash = 0;

	bool operator==(const PreparedShaderSource&) const = default;
};

class ShaderSourceSnapshot final
{
public:
	ShaderSourceSnapshot() = default;
	ShaderSourceSnapshot(ShaderSourceSnapshot&&) = default;
	ShaderSourceSnapshot(const ShaderSourceSnapshot&) = delete;

	const PreparedShaderSource& Prepare(const ShaderCompileRequest& request);
	void VerifyCurrent() const;

	const auto& GetFiles() const noexcept { return m_files; }

private:
	std::map<std::string, std::string, std::less<>> m_files;
	// Jobs borrow the prepared source through compilation and publication.
	std::deque<PreparedShaderSource> m_preparedSources;
};
