#include "PCH.h"
#include "Meshes/GpuMeshCache.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Meshes/GpuMeshPreparation.h"
#include "RHI/Public/Commands/RhiCommandSubmissionService.h"
#include <TaskScheduler_c.h>
#include <new>

#include <algorithm>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_gpuMeshCacheLogger, "Renderer.GpuMeshCache");

const GpuMesh* GpuMeshCache::Resolve(GpuMeshHandle handle) const noexcept
{
	if (!handle)
	{
		return nullptr;
	}

	const auto mesh = m_handles.find(handle.Value);
	return mesh != m_handles.end() ? mesh->second : nullptr;
}

GpuMeshHandle GpuMeshCache::AllocateHandle()
{
	const GpuMeshHandle handle{m_nextGpuMeshHandle++};
	if (m_nextGpuMeshHandle == 0u)
	{
		Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, "GPU mesh handle space is exhausted.");
	}

	return handle;
}

void GpuMeshCache::LaunchPendingPreparations()
{
	const std::size_t activePreparationCount = static_cast<std::size_t>(std::count_if(
		m_requests.begin(),
		m_requests.end(),
		[this](const auto& entry) noexcept
		{
			const MeshRequest& request = entry.second;
			return m_residency.GetState(request.Generation) == AssetResidencyState::Decoding;
		}));

	std::size_t availableSlots = activePreparationCount < kMaximumConcurrentPreparations ? kMaximumConcurrentPreparations - activePreparationCount : 0;
	for (auto& entry : m_requests)
	{
		MeshRequest& request = entry.second;
		if (availableSlots == 0)
		{
			return;
		}
		const bool bPending = m_residency.GetState(request.Generation) == AssetResidencyState::Reading && request.bWanted;
		if (!bPending || request.Prepared == nullptr)
		{
			continue;
		}
		const std::uint64_t decodedBytes = CalculateGpuMeshDecodedByteSize(request.Source);
		if (decodedBytes > m_residency.GetBudget().MaximumDecodedBytes)
		{
			Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, "GPU mesh preparation exceeds the decoded-byte budget.");
		}
		if (!m_residency.BeginDecoding(request.Generation, decodedBytes))
		{
			continue;
		}

		LaunchPreparation(request);
		--availableSlots;
	}
}

void GpuMeshCache::PrepareMesh(void* argument) noexcept
{
	auto& request = *static_cast<MeshRequest*>(argument);
	if (request.Stop.stop_requested())
	{
		return;
	}
	try
	{
		*request.Prepared = PrepareGpuMesh(request.Source);
	}
	catch (...)
	{
		request.Failure = std::current_exception();
	}
}

void GpuMeshCache::LaunchPreparation(MeshRequest& request)
{
	if (m_cpu)
	{
		const auto config = enkiGetTaskSchedulerConfig(m_cpu);
		const auto worker = config.numExternalTaskThreads + 1 + static_cast<std::uint32_t>(request.Handle.Value % config.numTaskThreadsToCreate);
		request.Preparation = enkiCreatePinnedTask(m_cpu, PrepareMesh, worker);
		if (!request.Preparation)
		{
			(void) m_residency.Cancel(request.Generation);
			throw std::bad_alloc();
		}
		enkiSetArgsPinnedTask(request.Preparation, &request);
		enkiAddPinnedTask(m_cpu, request.Preparation);
	}
	else
	{
		PrepareMesh(&request);
	}
}

void GpuMeshCache::ConsumeCompletedPreparations() noexcept
{
	for (auto& entry : m_requests)
	{
		MeshRequest& request = entry.second;
		if (m_residency.GetState(request.Generation) != AssetResidencyState::Decoding)
		{
			continue;
		}
		if (request.Preparation && !enkiIsPinnedTaskComplete(m_cpu, request.Preparation))
		{
			continue;
		}
		if (request.Preparation)
		{
			enkiDeletePinnedTask(m_cpu, request.Preparation);
			request.Preparation = nullptr;
		}

		if (!request.bWanted)
		{
			(void) m_residency.Cancel(request.Generation);
			request.Prepared.reset();
			continue;
		}

		if (request.Failure)
		{
			try
			{
				std::rethrow_exception(request.Failure);
			}
			catch (const std::exception& error)
			{
				Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, error.what());
			}
			catch (...)
			{
				Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, "GPU mesh preparation failed.");
			}
		}

		if (request.Prepared == nullptr)
		{
			Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, "GPU mesh preparation produced no payload.");
		}

		const std::uint64_t decodedBytes = request.Prepared->GetDecodedByteSize();
		if (!m_residency.PublishReadyForUpload(request.Generation, decodedBytes, request.Prepared->GetResidentByteSize()))
		{
			Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, "GPU mesh generation exceeded residency capacity.");
		}
	}
}

void GpuMeshCache::ActivateResidentMeshes() noexcept
{
	for (auto& [key, request] : m_requests)
	{
		if (request.Uploaded == nullptr)
		{
			continue;
		}

		const AssetResidencyState state = m_residency.GetState(request.Generation);
		if (!request.bWanted && state == AssetResidencyState::Retired)
		{
			request.Uploaded.reset();
			continue;
		}

		if (!request.bWanted || state != AssetResidencyState::Resident)
		{
			continue;
		}

		const auto [active, bInserted] = m_cache.emplace(key, ActiveMesh{.Generation = request.Generation, .Mesh = std::move(request.Uploaded)});
		if (!bInserted)
		{
			Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, "GPU mesh generation was activated twice.");
		}

		m_handles[request.Handle.Value] = active->second.Mesh.get();
	}
}

void GpuMeshCache::RemoveTerminalRequests() noexcept
{
	std::erase_if(
		m_requests,
		[this](const auto& entry) noexcept
		{
			const MeshRequest& request = entry.second;
			const auto state = m_residency.GetState(request.Generation);
			const bool bTerminal = state == AssetResidencyState::Resident || state == AssetResidencyState::Retired;
			return bTerminal && !request.Preparation && !request.Prepared && !request.Uploaded;
		});
}

void GpuMeshCache::RetireActiveMesh(ActiveMesh& mesh) noexcept
{
	if (!m_residency.BeginEviction(mesh.Generation, m_submissions.CaptureLastSubmittedState()))
	{
		Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, "Resident GPU mesh could not enter eviction.");
	}
	mesh.Mesh.reset();
}
