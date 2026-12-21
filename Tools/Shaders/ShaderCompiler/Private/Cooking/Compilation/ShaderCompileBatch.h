#pragma once

#include "Cooking/Compilation/ShaderCompileJob.h"

#include <span>
#include <vector>

class ShaderSourceSnapshot;

class ShaderCompileBatch final
{
public:
	static ShaderCompileBatch Compile(std::span<const ShaderCompileJob> jobs, const ShaderSourceSnapshot& sources);

	const ShaderCompileResult& GetResultForJob(std::size_t jobIndex) const noexcept { return m_results[m_producerForJob[jobIndex]]; }

private:
	ShaderCompileBatch() = default;

	std::vector<ShaderCompileResult> m_results;
	std::vector<std::size_t> m_producerForJob;
};
