// Runs the compiled frame: records each batch, on the render thread or spread over the frame-critical workers, and submits it to its queue.

#include "FrameGraph/Execution/FrameGraphExecutor.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "FrameGraph/Execution/FrameGraphExecutionSettings.h"
#include "FrameGraph/Execution/FrameGraphPassResources.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "FrameGraph/Execution/PassExecutionDiagnostics.h"
#include "FrameGraph/Resources/FrameGraphResource.h"
#include "Platform/Public/Threading/TaskLanes.h"
#include "RHI/Public/Commands/RhiCommandListExecutor.h"

#include <TaskScheduler.h>
#include <exception>
#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_frameGraphExecutorLogger, "Renderer.FrameGraph");

FrameGraphExecutor::FrameGraphExecutor(const FrameGraphPassResources& resources, const FrameGraphPlan& plan, RhiCommandListExecutor& commandListExecutor, const TaskLanes& tasks) :
	m_resources(resources),
	m_plan(plan),
	m_commandListExecutor(commandListExecutor),
	m_tasks(tasks)
{
}

void FrameGraphExecutor::Execute()
{
	m_commandListExecutor.PrepareCommandRecording();
	RecordBarriers(m_commandListExecutor.GetCurrentGraphicsCommandList(), "FrameBegin", m_plan.InitialBarriers);
	// Every queue starts after the frame-begin barriers and the uploads recorded before the graph.
	m_initializationToken = m_commandListExecutor.SubmitCurrentGraphicsCommandList();

	for (const FrameGraphSubmissionBatch& batch : m_plan.Batches)
	{
		SubmitBatch(batch);
	}

	RhiCommandList& finalCommandList = m_commandListExecutor.BeginCurrentGraphicsCommandList();
	RecordBarriers(finalCommandList, "FrameEnd", m_plan.FinalBarriers);
}

void FrameGraphExecutor::SubmitBatch(const FrameGraphSubmissionBatch& batch)
{
	std::vector<RhiCommandRecordingLease> recordings = RecordsInParallel(batch) ? RecordInParallel(batch) : RecordSerially(batch);

	RhiSubmissionState waits;
	if (batch.Queue != RhiQueueType::Graphics)
	{
		waits.MarkUsed(m_initializationToken);
	}
	for (const std::optional<FrameGraphBatchIndex> dependency : batch.WaitForBatches)
	{
		if (dependency)
		{
			waits.MarkUsed(m_batchTokens[*dependency]);
		}
	}
	const RhiSubmissionToken token = m_commandListExecutor.SubmitCommandRecordingBatch(recordings, waits);
	m_batchTokens.push_back(token);
}

bool FrameGraphExecutor::RecordsInParallel(const FrameGraphSubmissionBatch& batch) const noexcept
{
	const enki::TaskScheduler* const scheduler = m_tasks.GetFrameCritical();
	const bool bHasWorkers = scheduler != nullptr && scheduler->GetConfig().numTaskThreadsToCreate >= 2;
	return bHasWorkers && batch.Chunks.size() > 1 && CVarRendererParallelFrameGraphRecording.Get();
}

std::vector<RhiCommandRecordingLease> FrameGraphExecutor::RecordSerially(const FrameGraphSubmissionBatch& batch) const
{
	std::vector<RhiCommandRecordingLease> leases;
	RhiCommandRecordingLease& lease = leases.emplace_back(m_commandListExecutor.AcquireCommandRecordingLease(batch.Queue));
	for (const FrameGraphRecordingChunk& chunk : batch.Chunks)
	{
		RecordChunk(chunk, lease.GetCommandList());
	}
	lease.Close();
	return leases;
}

struct FrameGraphExecutor::ChunkTask final : enki::IPinnedTask
{
	const FrameGraphExecutor* Executor = nullptr;
	const FrameGraphRecordingChunk* Chunk = nullptr;
	RhiCommandRecordingLease* Lease = nullptr;
	std::exception_ptr Failure;

	void Execute() noexcept override
	{
		try
		{
			Executor->RecordChunk(*Chunk, Lease->GetCommandList());
			Lease->Close();
		}
		catch (...)
		{
			Failure = std::current_exception();
		}
	}
};

std::vector<RhiCommandRecordingLease> FrameGraphExecutor::RecordInParallel(const FrameGraphSubmissionBatch& batch) const
{
	std::vector<RhiCommandRecordingLease> leases;
	for (const FrameGraphRecordingChunk& chunk : batch.Chunks)
	{
		const RhiCommandRecordingOwner owner = chunk.bOnWorker ? RhiCommandRecordingOwner::Worker : RhiCommandRecordingOwner::Coordinator;
		leases.push_back(m_commandListExecutor.AcquireCommandRecordingLease(batch.Queue, owner));
	}

	enki::TaskScheduler& scheduler = *m_tasks.GetFrameCritical();
	const enki::TaskSchedulerConfig config = scheduler.GetConfig();
	std::vector<ChunkTask> tasks(batch.Chunks.size());
	for (std::uint32_t index = 0; index < tasks.size(); ++index)
	{
		const FrameGraphRecordingChunk& chunk = batch.Chunks[index];
		if (chunk.bOnWorker)
		{
			ChunkTask& task = tasks[index];
			task.Executor = this;
			task.Chunk = &chunk;
			task.Lease = &leases[index];
			task.threadNum = config.numExternalTaskThreads + 1 + index % config.numTaskThreadsToCreate;
			scheduler.AddPinnedTask(&task);
		}
		else
		{
			// Render-thread passes may change services the workers read.
			WaitForWorkers(tasks);
			RecordChunk(chunk, leases[index].GetCommandList());
			leases[index].Close();
		}
	}
	WaitForWorkers(tasks);
	for (const ChunkTask& task : tasks)
	{
		if (task.Failure)
		{
			std::rethrow_exception(task.Failure);
		}
	}
	return leases;
}

void FrameGraphExecutor::WaitForWorkers(std::span<const ChunkTask> tasks) const
{
	for (const ChunkTask& task : tasks)
	{
		m_tasks.GetFrameCritical()->WaitforTask(&task);
	}
}

void FrameGraphExecutor::RecordChunk(const FrameGraphRecordingChunk& chunk, RhiCommandList& commandList) const
{
	std::string label;
	if (CVarRendererDiagnosticMarkerVerbosity.Get() != RendererDiagnosticMarkerVerbosity::Off)
	{
		label = std::format("GPU Frame/{}/Passes {}-{}", RhiQueueTypeToString(commandList.GetQueueType()), chunk.FirstPass, chunk.FirstPass + chunk.PassCount - 1);
	}
	const ScopedGpuEvent chunkScope(commandList, label, {.Red = 180, .Green = 200, .Blue = 220});
	for (const FrameGraphPass& pass : std::span(m_plan.Passes).subspan(chunk.FirstPass, chunk.PassCount))
	{
		RecordPass(pass, commandList);
	}
}

void FrameGraphExecutor::RecordPass(const FrameGraphPass& pass, RhiCommandList& commandList) const
{
	// Declared resources stay alive until the GPU has run the command list, even when their owner lets go earlier.
	for (const PassResourceDeclaration& declaration : pass.Declarations)
	{
		commandList.TrackResource(m_resources.GetResource(declaration.handle).access.resource);
	}
	RecordBarriers(commandList, pass.Name, pass.BarriersBefore);

	PassExecutionDiagnostics diagnostics(commandList, pass);
	PassCommandContext context{commandList, diagnostics, m_resources};
	pass.Execute(context);
	if (pass.Kind == FrameGraphPassKind::ExternalProvider)
	{
		commandList.ResetBoundState();
	}
	RecordBarriers(commandList, pass.Name, pass.BarriersAfter);
}

void FrameGraphExecutor::RecordBarriers(RhiCommandList& commandList, std::string_view passName, std::span<const FrameGraphBarrier> barriers) const
{
	if (!barriers.empty() && PassExecutionDiagnostics::EmitsDetailedMarkers(commandList))
	{
		commandList.InsertDiagnosticMarker(std::format("Renderer.FrameGraph.{}.ResourceBarriers", passName), {.Red = 120, .Green = 160, .Blue = 220});
	}
	for (const FrameGraphBarrier& barrier : barriers)
	{
		const FrameGraphResource& resource = m_resources.GetResource(barrier.Handle);
		if (!resource.access.resource)
		{
			const auto message = std::format("Frame graph barrier in pass '{}' has no native resource for '{}'.", passName, resource.debugName);
			Diagnostics::Fatal(g_frameGraphExecutorLogger, __FILE__, __LINE__, message);
		}
		if (barrier.Before == barrier.After)
		{
			commandList.UnorderedAccessBarrier(resource.access.resource);
		}
		else
		{
			commandList.TransitionResource(resource.access.resource, barrier.Before, barrier.After);
		}
	}
}
