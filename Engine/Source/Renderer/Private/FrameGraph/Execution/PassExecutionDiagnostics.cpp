#include "FrameGraph/Execution/PassExecutionDiagnostics.h"

#include "RHI/Public/Commands/RhiCommandList.h"
#include "FrameGraph/Execution/FrameGraphExecutionSettings.h"

#include <format>

PassExecutionDiagnostics::PassExecutionDiagnostics(RhiCommandList& commands, std::string_view passScopeLabel, FrameGraphPassKind passKind) noexcept :
	m_commands(commands),
	m_passScopeLabel(passScopeLabel),
	m_passColor(GetPassEventColor(passKind))
{
}

ScopedGpuEvent PassExecutionDiagnostics::BeginPassGpuScope() noexcept
{
	return ScopedGpuEvent(m_commands, m_passScopeLabel, m_passColor);
}

ScopedGpuEvent PassExecutionDiagnostics::BeginGpuScope(std::string_view label) noexcept
{
	return EmitsDetailedMarkers(m_commands) ? ScopedGpuEvent(m_commands, std::format("{}/{}", m_passScopeLabel, label), m_passColor) : ScopedGpuEvent{};
}

bool PassExecutionDiagnostics::EmitsDetailedMarkers(const RhiCommandList& commands) noexcept
{
	return CVarRendererDiagnosticMarkerVerbosity.Get() == RendererDiagnosticMarkerVerbosity::Detailed && commands.SupportsDiagnosticScopes();
}

RhiDiagnosticLabelColor PassExecutionDiagnostics::GetPassEventColor(FrameGraphPassKind passKind) noexcept
{
	switch (passKind)
	{
		case FrameGraphPassKind::Raster:
			return RhiDiagnosticLabelColor{.Red = 76, .Green = 148, .Blue = 255, .Alpha = 255};

		case FrameGraphPassKind::Compute:
			return RhiDiagnosticLabelColor{.Red = 255, .Green = 162, .Blue = 76, .Alpha = 255};

		case FrameGraphPassKind::RayTracing:
			return RhiDiagnosticLabelColor{.Red = 238, .Green = 112, .Blue = 214, .Alpha = 255};

		case FrameGraphPassKind::Transfer:
			return RhiDiagnosticLabelColor{.Red = 115, .Green = 204, .Blue = 122, .Alpha = 255};

		case FrameGraphPassKind::ExternalProvider:
			return RhiDiagnosticLabelColor{.Red = 186, .Green = 128, .Blue = 255, .Alpha = 255};

		default:
			return RhiDiagnosticLabelColor{.Red = 224, .Green = 224, .Blue = 224, .Alpha = 255};
	}
}
