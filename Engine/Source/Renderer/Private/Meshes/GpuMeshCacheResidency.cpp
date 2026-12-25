// The progress of a requested mesh from asset to resident GPU mesh.

#include "PCH.h"
#include "Meshes/GpuMeshCache.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Meshes/GpuMeshPreparation.h"
#include <TaskScheduler.h>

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
		[](const auto& entry) noexcept
		{
			return entry.second.Residency.State == AssetResidencyState::Decoding;
		}));

	std::size_t availableSlots = activePreparationCount < kMaximumConcurrentPreparations ? kMaximumConcurrentPreparations - activePreparationCount : 0;
	for (auto& entry : m_requests)
	{
		MeshRequest& request = entry.second;
		if (availableSlots == 0)
		{
			return;
		}
		const bool bPending = request.Residency.State == AssetResidencyState::Reading && request.bWanted;
		if (!bPending || request.Prepared == nullptr)
		{
			continue;
		}
		const std::uint64_t decodedBytes = CalculateGpuMeshDecodedByteSize(request.Source);
		if (decodedBytes > m_residency.GetBudget().MaximumDecodedBytes)
		{
			Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, "GPU mesh preparation exceeds the decoded-byte budget.");
		}
		if (!m_residency.BeginDecoding(request.Residency, decodedBytes))
		{
			continue;
		}

		LaunchPreparation(request);
		--availableSlots;
	}
}

void GpuMeshCache::PrepareMesh(MeshRequest& request) noexcept
{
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
		const enki::TaskSchedulerConfig config = m_cpu->GetConfig();
		const std::uint32_t worker = config.numExternalTaskThreads + 1 + static_cast<std::uint32_t>(request.Handle.Value % config.numTaskThreadsToCreate);
		try
		{
			request.Preparation = std::make_unique<enki::LambdaPinnedTask>(worker, [&request] { PrepareMesh(request); });
		}
		catch (...)
		{
			m_residency.Cancel(request.Residency);
			request.Prepared.reset();
			throw;
		}
		m_cpu->AddPinnedTask(request.Preparation.get());
	}
	else
	{
		PrepareMesh(request);
	}
}

void GpuMeshCache::ConsumeCompletedPreparations() noexcept
{
	for (auto& entry : m_requests)
	{
		MeshRequest& request = entry.second;
		if (request.Residency.State != AssetResidencyState::Decoding)
		{
			continue;
		}
		if (request.Preparation && !request.Preparation->GetIsComplete())
		{
			continue;
		}
		request.Preparation.reset();

		if (!request.bWanted)
		{
			m_residency.Cancel(request.Residency);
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
		if (!m_residency.PublishReadyForUpload(request.Residency, decodedBytes, request.Prepared->GetResidentByteSize()))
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

		m_residency.SettleUpload(request.Residency, m_submissions);
		if (request.Residency.State == AssetResidencyState::Retired)
		{
			request.Uploaded.reset();
			continue;
		}

		if (request.Residency.State != AssetResidencyState::Resident)
		{
			continue;
		}

		const auto [active, bInserted] = m_cache.emplace(key, ActiveMesh{std::move(request.Uploaded), request.Residency.UploadBytes});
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
		[](const auto& entry) noexcept
		{
			const MeshRequest& request = entry.second;
			const auto state = request.Residency.State;
			const bool bTerminal = state == AssetResidencyState::Resident || state == AssetResidencyState::Retired;
			return bTerminal && !request.Preparation && !request.Prepared && !request.Uploaded;
		});
}
