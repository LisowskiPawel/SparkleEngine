#include "Cooking/Compilation/ShaderCompileBatch.h"

#include "Cooking/Compilation/Dxc/DxcBatch.h"
#include "Verification/ShaderParameterStructVerifier.h"

#include <algorithm>
#include <unordered_map>

static std::vector<std::size_t> SelectProducers(std::span<const ShaderCompileJob> jobs, std::vector<std::size_t>& producerForJob)
{
	std::vector<std::size_t> producerJobs;
	producerForJob.reserve(jobs.size());
	std::unordered_multimap<ShaderCompileInputHash, std::size_t> producersByHash;

	for (std::size_t jobIndex = 0; jobIndex < jobs.size(); ++jobIndex)
	{
		const ShaderCompileJob& job = jobs[jobIndex];
		const auto [first, end] = producersByHash.equal_range(job.InputHash);
		const auto matching = std::find_if(first, end, [&](const auto& candidate) { return jobs[producerJobs[candidate.second]].HasSameCompilerInput(job); });
		if (matching != end)
		{
			producerForJob.push_back(matching->second);
			continue;
		}
		const auto producerIndex = producerJobs.size();
		producerJobs.push_back(jobIndex);
		producersByHash.emplace(job.InputHash, producerIndex);
		producerForJob.push_back(producerIndex);
	}
	return producerJobs;
}

ShaderCompileBatch ShaderCompileBatch::Compile(std::span<const ShaderCompileJob> jobs, const ShaderSourceSnapshot& sources)
{
	ShaderCompileBatch batch;
	const auto producerJobs = SelectProducers(jobs, batch.m_producerForJob);
	batch.m_results = CompileDxcProducers(jobs, producerJobs, sources);
	for (std::size_t jobIndex = 0; jobIndex < jobs.size(); ++jobIndex)
	{
		VerifyCookedShaderParameters(jobs[jobIndex], batch.GetResultForJob(jobIndex).Reflection);
	}
	return batch;
}
