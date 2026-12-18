#include "PCH.h"

#include "Cooking/Compilation/ShaderCompileBatch.h"

#include "Cooking/Compilation/ShaderMake/ShaderMakeBatch.h"
#include "Verification/ShaderParameterStructVerifier.h"

#include <unordered_map>

static std::vector<std::size_t> SelectProducers(std::span<const ShaderCompileJob> jobs, std::vector<std::size_t>& producerForJob)
{
	std::vector<std::size_t> producerJobs;
	producerForJob.reserve(jobs.size());
	std::unordered_map<ShaderCompileInputHash, std::vector<std::size_t>> producersByHash;

	for (std::size_t jobIndex = 0; jobIndex < jobs.size(); ++jobIndex)
	{
		const ShaderCompileJob& job = jobs[jobIndex];
		std::size_t producerIndex = producerJobs.size();
		if (const auto matchingHash = producersByHash.find(job.InputHash); matchingHash != producersByHash.end())
		{
			for (const std::size_t candidateProducer : matchingHash->second)
			{
				if (jobs[producerJobs[candidateProducer]].HasSameCompilerInput(job))
				{
					producerIndex = candidateProducer;
					break;
				}
			}
		}
		if (producerIndex == producerJobs.size())
		{
			producerJobs.push_back(jobIndex);
			producersByHash[job.InputHash].push_back(producerIndex);
		}
		producerForJob.push_back(producerIndex);
	}
	return producerJobs;
}

ShaderCompileBatch ShaderCompileBatch::Compile(const ShaderCookSettings& settings, std::span<const ShaderCompileJob> jobs, const ShaderSourceSnapshot& sources)
{
	ShaderCompileBatch batch;
	const auto producerJobs = SelectProducers(jobs, batch.m_producerForJob);
	batch.m_results = CompileShaderMakeProducers(settings, jobs, producerJobs, sources);
	for (std::size_t jobIndex = 0; jobIndex < jobs.size(); ++jobIndex)
	{
		VerifyCookedShaderParameters(jobs[jobIndex], batch.GetResultForJob(jobIndex).Reflection);
	}
	return batch;
}
