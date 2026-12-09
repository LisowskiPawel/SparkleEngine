#include "PCH.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"
#include "Diagnostics/GpuCrash/GpuCrashIncidentSink.h"

#include <algorithm>
#include <cstring>
#include <thread>

GpuCrashSession::SinkBorrow::SinkBorrow(GpuCrashSession& session) noexcept :
    m_session(session)
{
	std::lock_guard lock(session.m_sinkMutex);
	if (session.m_bAccepting && session.m_sink != nullptr)
	{
		m_sink = session.m_sink.get();
		++session.m_borrows;
	}
}

GpuCrashSession::SinkBorrow::~SinkBorrow()
{
	if (m_sink != nullptr)
	{
		std::lock_guard lock(m_session.m_sinkMutex);
		--m_session.m_borrows;
	}
}

GpuCrashIncidentSink* GpuCrashSession::SinkBorrow::Get() const noexcept
{
	return m_sink;
}

void GpuCrashSession::Incomplete() noexcept
{
	SinkBorrow borrow(*this);
	if (auto* sink = borrow.Get())
	{
		sink->MarkIncomplete();
	}
}

void GpuCrashSession::Enqueue(RhiGpuCrashArtifactId id, std::span<const std::byte> bytes) noexcept
{
	SinkBorrow borrow(*this);
	if (auto* sink = borrow.Get())
	{
		sink->Enqueue(id, bytes);
	}
}

bool GpuCrashSession::CloseArtifactIntake(std::chrono::steady_clock::time_point deadline) noexcept
{
	for (;;)
	{
		{
			std::lock_guard lock(m_sinkMutex);
			m_bAccepting = false;
			if (m_borrows == 0)
			{
				return true;
			}
		}
		if (std::chrono::steady_clock::now() >= deadline)
		{
			return false;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
}

void GFSDK_AFTERMATH_CALL GpuCrashSession::DumpCallback(const void* data, std::uint32_t size, void* user) noexcept
{
	auto& session = *static_cast<GpuCrashSession*>(user);
	try
	{
		if (data == nullptr || size == 0)
		{
			session.Incomplete();
			return;
		}
		session.Enqueue({RhiGpuCrashArtifactKind::Dump}, {static_cast<const std::byte*>(data), size});
	}
	catch (...)
	{
		session.Incomplete();
	}
}

void GFSDK_AFTERMATH_CALL GpuCrashSession::DebugCallback(const void* data, std::uint32_t size, void* user) noexcept
{
	auto& session = *static_cast<GpuCrashSession*>(user);
	try
	{
		GFSDK_Aftermath_ShaderDebugInfoIdentifier id{};
		if (!session.m_aftermath.ReadShaderDebugIdentifier(data, size, id))
		{
			session.Incomplete();
			return;
		}
		session.Enqueue({RhiGpuCrashArtifactKind::ShaderDebugInfo, id.id[0], id.id[1]}, {static_cast<const std::byte*>(data), size});
	}
	catch (...)
	{
		session.Incomplete();
	}
}

void GFSDK_AFTERMATH_CALL GpuCrashSession::DescriptionCallback(PFN_GFSDK_Aftermath_AddGpuCrashDumpDescription add, void* user) noexcept
{
	try
	{
		add(GFSDK_Aftermath_GpuCrashDumpDescriptionKey_ApplicationName, "Sparkle");
		add(GFSDK_Aftermath_GpuCrashDumpDescriptionKey_UserDefined, static_cast<GpuCrashSession*>(user)->m_incidentId.data());
	}
	catch (...)
	{
		static_cast<GpuCrashSession*>(user)->Incomplete();
	}
}

void GFSDK_AFTERMATH_CALL GpuCrashSession::MarkerCallback(const void* marker, std::uint32_t size, void* user, PFN_GFSDK_Aftermath_ResolveMarker resolve) noexcept
{
	auto& session = *static_cast<GpuCrashSession*>(user);
	try
	{
		// Only Vulkan tokens need resolution. D3D12 supplies copied marker bytes.
		if (size != 0)
		{
			return;
		}
		std::array<char, 128> copy{};
		const auto text = session.Markers().Resolve(marker);
		std::copy(text.begin(), text.end(), copy.begin());
		resolve(copy.data(), static_cast<std::uint32_t>(strnlen(copy.data(), copy.size())));
	}
	catch (...)
	{
		session.Incomplete();
	}
}
