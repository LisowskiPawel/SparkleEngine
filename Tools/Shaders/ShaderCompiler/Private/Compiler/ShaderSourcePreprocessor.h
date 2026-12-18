#pragma once

#include "Compiler/ShaderCompileRequest.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

struct ShaderSourceDependencies final
{
	std::uint64_t closureHash = 0;
	std::vector<std::string> virtualPaths;
};

class ShaderSourceSnapshot final
{
public:
	ShaderSourceDependencies Prepare(ShaderCompileRequest& request);
	void VerifyCurrent() const;

	const auto& GetFiles() const noexcept { return m_files; }

private:
	std::map<std::string, std::string> m_files;
};
