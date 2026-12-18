#pragma once

#include "Cooking/Compilation/ShaderCompileJob.h"

#include <cstddef>
#include <span>
#include <vector>

struct ShaderCookSettings;
class ShaderSourceSnapshot;

class ShaderCompileBatch final
{
public:
	static ShaderCompileBatch Compile(const ShaderCookSettings& settings, std::span<const ShaderCompileJob> jobs, const ShaderSourceSnapshot& sources);

	const ShaderCompileResult& GetResultForJob(std::size_t jobIndex) const noexcept { return m_results[m_producerForJob[jobIndex]]; }

private:
	ShaderCompileBatch() = default;

	std::vector<ShaderCompileResult> m_results;
	std::vector<std::size_t> m_producerForJob;
};
