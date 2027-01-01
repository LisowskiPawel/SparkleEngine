// Turns the passes a frame declared into an execution plan: which run, on which queue, behind which barriers, and in which command list.

#include "FrameGraph/Compiler/FrameGraphCompiler.h"

#include "FrameGraph/Resources/FrameGraphResource.h"
#include "RHI/Public/Commands/RhiCommandRecordingLease.h"

#include <algorithm>
#include <cassert>
#include <ranges>

// Enough work to repay a command list of its own.
static constexpr std::size_t MinimumChunkCost = 16;

// The graph shares the graphics queue's leases with others: what precedes the graph, what follows it, and a readback.
static constexpr std::size_t ReservedGraphicsCommandLists = 3;

FrameGraphCompiler::FrameGraphCompiler(FrameGraphPlan& plan, std::span<const FrameGraphResource> resources, const RhiQueueCapabilities& queueCapabilities) noexcept :
	m_plan(plan),
	m_resources(resources),
	m_queueCapabilities(queueCapabilities)
{
}

void FrameGraphCompiler::CompilePasses()
{
	CullPasses();
	AssignQueues();
}

void FrameGraphCompiler::CompileSubmission()
{
	for (FrameGraphPassIndex passIndex = 0; passIndex < m_plan.Passes.size(); ++passIndex)
	{
		BuildPassBarriers(passIndex);
	}

	BuildFinalBarriers();
	BuildSubmissionBatches();
}

// The frame needs its back buffer and what is extracted from it; a pass is needed when it writes something a later pass needs.
void FrameGraphCompiler::CullPasses()
{
	std::vector<bool> neededResources;
	const auto resourceCount = m_resources.size();
	neededResources.reserve(resourceCount);
	for (const FrameGraphResource& resource : m_resources)
	{
		neededResources.push_back(resource.Kind == FrameGraphResourceKind::BackBuffer || resource.ExtractionTarget != nullptr);
	}

	const auto writesNeededResource = [&neededResources](const PassResourceDeclaration& declaration)
	{
		const bool bMatches = WritesResource(declaration.Usage) && neededResources[declaration.Handle.Index];
		return bMatches;
	};

	std::vector<FrameGraphPass> neededPasses;
	const auto passCount = m_plan.Passes.size();
	neededPasses.reserve(passCount);
	for (FrameGraphPass& pass : m_plan.Passes | std::views::reverse)
	{
		const bool bHasMatch = std::ranges::any_of(pass.Declarations, writesNeededResource);
		if (bHasMatch)
		{
			for (const PassResourceDeclaration& declaration : pass.Declarations)
			{
				neededResources[declaration.Handle.Index] = true;
			}

			neededPasses.push_back(std::move(pass));
		}
	}

	std::ranges::reverse(neededPasses);
	m_plan.Passes = std::move(neededPasses);
}

void FrameGraphCompiler::AssignQueues() noexcept
{
	for (FrameGraphPass& pass : m_plan.Passes)
	{
		const bool bSupportsIndependent = m_queueCapabilities.SupportsIndependent(pass.Queue);
		if (!bSupportsIndependent)
		{
			pass.Queue = RhiQueueType::Graphics;
		}
	}
}

// Passes that record through objects of the render thread stay on it.
static bool RecordsOnWorker(FrameGraphPassKind kind) noexcept
{
	switch (kind)
	{
		case FrameGraphPassKind::Raster:
		case FrameGraphPassKind::Compute:
		case FrameGraphPassKind::RayTracing:
			return true;
		case FrameGraphPassKind::AccelerationStructureBuild:
		case FrameGraphPassKind::Transfer:
		case FrameGraphPassKind::ExternalProvider:
			return false;
	}

	assert(false);
	return false;
}

static std::size_t EstimateRecordingCost(const FrameGraphPass& pass) noexcept
{
	const auto estimateRecordingCost = 1 + pass.Declarations.size() + pass.BarriersBefore.size() + pass.BarriersAfter.size();
	return estimateRecordingCost;
}

// Splits a batch between the workers and the render thread; an expensive batch gets larger chunks rather than more of them.
static std::vector<FrameGraphRecordingChunk> SplitIntoChunks(std::span<const FrameGraphPass> passes, FrameGraphPassIndex firstPass, std::size_t maximumChunks)
{
	// Each run of render-thread passes takes a command list of its own, so the workers divide only what is left of the budget.
	std::size_t workerCost = 0;
	std::size_t renderThreadRuns = 0;
	bool bPreviousOnWorker = true;
	for (const FrameGraphPass& pass : passes)
	{
		const bool bOnWorker = RecordsOnWorker(pass.Kind);
		if (bOnWorker)
		{
			workerCost += EstimateRecordingCost(pass);
		}

		const bool bStartsRenderThreadRun = !bOnWorker && bPreviousOnWorker;
		if (bStartsRenderThreadRun)
		{
			++renderThreadRuns;
		}

		bPreviousOnWorker = bOnWorker;
	}

	const std::size_t workerChunks = maximumChunks > renderThreadRuns ? maximumChunks - renderThreadRuns : 1;
	const std::size_t targetCost = (std::max) (MinimumChunkCost, workerCost / workerChunks + 1);

	std::vector<FrameGraphRecordingChunk> chunks;
	std::size_t chunkCost = 0;
	for (std::uint32_t index = 0; index < passes.size(); ++index)
	{
		const bool bOnWorker = RecordsOnWorker(passes[index].Kind);
		const bool bChunkFull = bOnWorker && chunkCost >= targetCost;
		const bool bNeedsNewChunk = chunks.empty() || chunks.back().bOnWorker != bOnWorker;
		const bool bStartChunk = bNeedsNewChunk || bChunkFull;
		if (bStartChunk)
		{
			chunks.push_back({.FirstPass = firstPass + index, .bOnWorker = bOnWorker});
			chunkCost = 0;
		}

		++chunks.back().PassCount;
		chunkCost += EstimateRecordingCost(passes[index]);
	}

	// A single worker chunk records nothing in parallel: the render thread takes the whole batch.
	const bool bParallel = std::ranges::count(chunks, true, &FrameGraphRecordingChunk::bOnWorker) >= 2;
	const bool bUseSerialExecution = !bParallel || chunks.size() > maximumChunks;
	if (bUseSerialExecution)
	{
		std::vector<FrameGraphRecordingChunk> splitIntoChunks = {{.FirstPass = firstPass, .PassCount = static_cast<std::uint32_t>(passes.size())}};
		return splitIntoChunks;
	}

	return chunks;
}

void FrameGraphCompiler::BuildSubmissionBatches()
{
	std::vector<FrameGraphBatchIndex> passBatches;
	const auto passCount = m_plan.Passes.size();
	passBatches.reserve(passCount);
	for (const FrameGraphPass& pass : m_plan.Passes)
	{
		JoinOrOpenBatch(pass, passBatches);
		passBatches.push_back(static_cast<FrameGraphBatchIndex>(m_plan.Batches.size() - 1));
	}

	// Every batch needs one list; what is left over lets the graphics batches record in parallel.
	const std::size_t graphicsBatches = std::ranges::count(m_plan.Batches, RhiQueueType::Graphics, &FrameGraphSubmissionBatch::Queue);
	const std::size_t neededLists = graphicsBatches + ReservedGraphicsCommandLists;
	std::size_t spareLists = RhiRecordingLeasesPerFrameQueue - (std::min) (neededLists, RhiRecordingLeasesPerFrameQueue);
	const std::span<const FrameGraphPass> passes(m_plan.Passes);
	for (FrameGraphBatchIndex batchIndex = 0; batchIndex < m_plan.Batches.size(); ++batchIndex)
	{
		const auto [first, last] = std::ranges::equal_range(passBatches, batchIndex);
		const auto firstPass = static_cast<FrameGraphPassIndex>(first - passBatches.begin());
		FrameGraphSubmissionBatch& batch = m_plan.Batches[batchIndex];
		const bool bSplits = batch.Queue == RhiQueueType::Graphics;
		const auto batchPasses = passes.subspan(firstPass, last - first);
		batch.Chunks = SplitIntoChunks(batchPasses, firstPass, bSplits ? 1 + spareLists : 1);
		spareLists -= bSplits ? batch.Chunks.size() - 1 : 0;
	}
}

// A pass joins the last batch when that runs on its queue and already waits for everything the pass depends on.
void FrameGraphCompiler::JoinOrOpenBatch(const FrameGraphPass& pass, std::span<const FrameGraphBatchIndex> passBatches)
{
	FrameGraphSubmissionBatch candidate{.Queue = pass.Queue};
	for (const FrameGraphPassIndex dependency : pass.WaitForPasses)
	{
		std::optional<FrameGraphBatchIndex>& latest = candidate.WaitForBatches[RhiQueueTypeToIndex(m_plan.Passes[dependency].Queue)];
		latest = (std::max) (latest, std::optional{passBatches[dependency]});
	}

	const bool bSameQueue = !m_plan.Batches.empty() && m_plan.Batches.back().Queue == pass.Queue;
	const bool bCanReuseBatch = bSameQueue && std::ranges::equal(candidate.WaitForBatches, m_plan.Batches.back().WaitForBatches, std::ranges::less_equal{});
	if (!bCanReuseBatch)
	{
		m_plan.Batches.push_back(std::move(candidate));
	}
}
