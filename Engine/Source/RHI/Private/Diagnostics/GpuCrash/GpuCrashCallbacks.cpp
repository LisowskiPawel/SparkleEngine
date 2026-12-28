// Answers Aftermath's requests for data while it writes a crash dump.

#include "PCH.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"
#include "Diagnostics/GpuCrash/GpuCrashIncidentSink.h"

#include <format>
#include <utility>

void GpuCrashSession::Incomplete() noexcept
{
	m_sink->MarkIncomplete();
}

void GpuCrashSession::Enqueue(std::string name, std::span<const std::byte> bytes) noexcept
{
	m_sink->Enqueue(std::move(name), bytes);
}

void GFSDK_AFTERMATH_CALL GpuCrashSession::DumpCallback(const void* data, std::uint32_t size, void* user) noexcept
{
	auto& session = *static_cast<GpuCrashSession*>(user);
	const bool bMissingData = data == nullptr;
	if (bMissingData)
	{
		session.Incomplete();
		return;
	}

	session.Enqueue("crash.nv-gpudmp", {static_cast<const std::byte*>(data), size});
}

void GFSDK_AFTERMATH_CALL GpuCrashSession::DebugCallback(const void* data, std::uint32_t size, void* user) noexcept
{
	auto& session = *static_cast<GpuCrashSession*>(user);
	GFSDK_Aftermath_ShaderDebugInfoIdentifier id{};
	const bool bReadShaderDebugIdentifier = static_cast<bool>(session.m_aftermath.ReadShaderDebugIdentifier(data, size, id));
	if (!bReadShaderDebugIdentifier)
	{
		session.Incomplete();
		return;
	}

	try
	{
		auto name = std::format("shader-{:016x}-{:016x}.nvdbg", id.id[0], id.id[1]);
		session.Enqueue(std::move(name), {static_cast<const std::byte*>(data), size});
	}
	catch (...)
	{
		session.Incomplete();
	}
}

void GFSDK_AFTERMATH_CALL GpuCrashSession::DescriptionCallback(PFN_GFSDK_Aftermath_AddGpuCrashDumpDescription add, void* user) noexcept
{
	add(GFSDK_Aftermath_GpuCrashDumpDescriptionKey_ApplicationName, "Sparkle");
	add(GFSDK_Aftermath_GpuCrashDumpDescriptionKey_UserDefined, static_cast<GpuCrashSession*>(user)->m_incidentId.c_str());
}

void GFSDK_AFTERMATH_CALL GpuCrashSession::MarkerCallback(const void* marker, std::uint32_t size, void* user, PFN_GFSDK_Aftermath_ResolveMarker resolve) noexcept
{
	// D3D12 supplies its marker bytes directly. Vulkan points to immutable text kept with the process anchor.
	const bool bMissingSize = size == 0;
	if (bMissingSize)
	{
		const auto text = static_cast<GpuCrashSession*>(user)->Markers().Resolve(marker);
		auto* const textData = text.data();
		resolve(textData, static_cast<std::uint32_t>(text.size()));
	}
}
