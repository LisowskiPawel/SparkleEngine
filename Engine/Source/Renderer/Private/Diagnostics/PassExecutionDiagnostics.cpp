#include "Diagnostics/PassExecutionDiagnostics.h"

#include "RHI/Public/Commands/RenderCommandList.h"
#include "CVars/RendererCVars.h"

#include <format>

PassExecutionDiagnostics::PassExecutionDiagnostics(RenderCommandList& commands, std::string_view passScopeLabel, EFrameGraphPassKind passKind) noexcept :
	m_commands(commands),
	m_passScopeLabel(passScopeLabel),
	m_passColor(GetPassEventColor(passKind))
{
}

ScopedGpuScope PassExecutionDiagnostics::BeginPassGpuScope() noexcept
{
	return ScopedGpuScope(m_commands, m_passScopeLabel, m_passColor);
}

ScopedGpuScope PassExecutionDiagnostics::BeginGpuScope(std::string_view label) noexcept
{
	return EmitsDetailedMarkers(m_commands) ? ScopedGpuScope(m_commands, std::format("{}/{}", m_passScopeLabel, label), m_passColor) : ScopedGpuScope{};
}

bool PassExecutionDiagnostics::EmitsDetailedMarkers(const RenderCommandList& commands) noexcept
{
	return CVarRendererDiagnosticMarkerVerbosity.Get() == RendererDiagnosticMarkerVerbosity::Detailed && commands.SupportsDiagnosticScopes();
}

RhiDiagnosticLabelColor PassExecutionDiagnostics::GetPassEventColor(EFrameGraphPassKind passKind) noexcept
{
	switch (passKind)
	{
		case EFrameGraphPassKind::Raster:
			return RhiDiagnosticLabelColor{.Red = 76, .Green = 148, .Blue = 255, .Alpha = 255};

		case EFrameGraphPassKind::Compute:
			return RhiDiagnosticLabelColor{.Red = 255, .Green = 162, .Blue = 76, .Alpha = 255};

		case EFrameGraphPassKind::RayTracing:
			return RhiDiagnosticLabelColor{.Red = 238, .Green = 112, .Blue = 214, .Alpha = 255};

		case EFrameGraphPassKind::Transfer:
			return RhiDiagnosticLabelColor{.Red = 115, .Green = 204, .Blue = 122, .Alpha = 255};

		case EFrameGraphPassKind::ExternalProvider:
			return RhiDiagnosticLabelColor{.Red = 186, .Green = 128, .Blue = 255, .Alpha = 255};

		default:
			return RhiDiagnosticLabelColor{.Red = 224, .Green = 224, .Blue = 224, .Alpha = 255};
	}
}
