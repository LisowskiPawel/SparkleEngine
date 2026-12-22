#include "PCH.h"
#include "Meshes/GpuMeshCache.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Meshes/GpuMeshPreparation.h"
#include "RHI/Public/Commands/RhiCommandSubmissionService.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include <TaskScheduler.h>

#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_gpuMeshCacheLogger, "Renderer.GpuMeshCache");

GpuMeshCache::GpuMeshCache(RenderHardwareInterface& renderHardwareInterface, RhiCommandSubmissionService& submissions, enki::TaskScheduler* cpu) :
	m_renderHardwareInterface(renderHardwareInterface),
	m_submissions(submissions),
	m_cpu(cpu)
{
}

GpuMeshCache::~GpuMeshCache() noexcept
{
	SettlePreparations();
}

void GpuMeshCache::SettlePreparations() noexcept
{
	m_stop.request_stop();
	bool bRegistered = false;
	for (auto& [key, request] : m_requests)
	{
		if (!request.Preparation)
		{
			continue;
		}
		if (!request.Preparation->GetIsComplete())
		{
			if (m_cpu->GetThreadNum() == enki::NO_THREAD_NUM)
			{
				if (!m_cpu->RegisterExternalTaskThread())
				{
					Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, "GPU mesh teardown could not acquire its reserved native CPU registration.");
				}
				bRegistered = true;
			}
			if (!bRegistered && m_cpu->GetThreadNum() != 0)
			{
				Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, "GPU mesh teardown requires its creator or the detached render owner.");
			}
			m_cpu->WaitforTask(request.Preparation.get());
		}
	}
	if (bRegistered)
	{
		m_cpu->DeRegisterExternalTaskThread();
	}
}

GpuMeshHandle GpuMeshCache::Request(const ImmutableRenderMeshHandle& mesh)
{
	if (!mesh.IsValid())
	{
		Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, "GPU mesh cache received an invalid mesh handle.");
	}

	const CacheKey key{mesh.GetAssetId(), mesh.GetGeneration()};
	const auto active = m_cache.find(key);
	if (active != m_cache.end())
	{
		return active->second.Mesh->GetHandle();
	}

	const auto existing = m_requests.find(key);
	if (existing != m_requests.end())
	{
		return existing->second.bWanted ? existing->second.Handle : GpuMeshHandle{};
	}

	const std::size_t maximumRequestCount = m_residency.GetBudget().MaximumRequestBacklog;
	if (m_requests.size() >= maximumRequestCount)
	{
		RemoveTerminalRequests();
	}
	if (m_requests.size() >= maximumRequestCount || !m_residency.HasRequestCapacity())
	{
		return {};
	}

	MeshRequest request;
	request.Source = mesh;
	request.Prepared = std::make_unique<GpuMeshPreparedData>();
	request.Handle = AllocateHandle();
	request.Stop = m_stop.get_token();
	const auto [pending, bInserted] = m_requests.emplace(key, std::move(request));
	if (!bInserted)
	{
		Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, "GPU mesh request was admitted twice.");
	}
	if (!m_residency.BeginRequest(pending->second.Residency))
	{
		Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, "GPU mesh request exceeded its backlog capacity.");
	}
	LaunchPendingPreparations();
	return pending->second.Handle;
}

void GpuMeshCache::UploadReadyMeshes(RenderCommandList& commandList)
{
	ConsumeCompletedPreparations();
	LaunchPendingPreparations();

	for (auto& entry : m_requests)
	{
		MeshRequest& request = entry.second;
		const bool bHasPayload = request.bWanted && request.Prepared;
		if (!bHasPayload || !m_residency.BeginUpload(request.Residency))
		{
			continue;
		}

		auto gpuMesh = std::make_unique<GpuMesh>(request.Handle, m_renderHardwareInterface, commandList, std::move(*request.Prepared));

		request.Prepared.reset();
		request.Uploaded = std::move(gpuMesh);
	}
}

void GpuMeshCache::RecordUploadSubmission(RhiSubmissionToken token) noexcept
{
	for (auto& [key, request] : m_requests)
	{
		if (!AssetResidency::RecordUploadSubmission(request.Residency, token))
		{
			Diagnostics::Fatal(g_gpuMeshCacheLogger, __FILE__, __LINE__, "GPU mesh upload submission could not enter residency.");
		}
	}
}

void GpuMeshCache::PollResidency() noexcept
{
	ConsumeCompletedPreparations();
	m_residency.SettleRetirements(m_submissions);
	ActivateResidentMeshes();
	RemoveTerminalRequests();
}

void GpuMeshCache::RetireSceneMeshes() noexcept
{
	for (auto& [key, request] : m_requests)
	{
		if (!request.bWanted)
		{
			continue;
		}
		request.bWanted = false;
		if (request.Residency.State != AssetResidencyState::Decoding)
		{
			m_residency.Cancel(request.Residency);
			request.Prepared.reset();
		}
	}

	m_handles.clear();
	const RhiSubmissionState lastUse = m_submissions.CaptureLastSubmittedState();
	for (const auto& [key, mesh] : m_cache)
	{
		m_residency.Retire(mesh.ResidentBytes, lastUse);
	}
	m_cache.clear();
}
