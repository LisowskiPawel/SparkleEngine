// The GPU debugger scopes of one pass: the pass scope itself and the named scopes a pass opens inside it.

#include "FrameGraph/Execution/PassExecutionDiagnostics.h"

#include "FrameGraph/Compiler/FrameGraphPlan.h"
#include "FrameGraph/Execution/PassDiagnosticSettings.h"
#include "RHI/Public/Diagnostics/RhiGpuCrash.h"

#include <format>
#include <string>

static RhiDiagnosticLabelColor GetPassColor(FrameGraphPassKind kind) noexcept
{
	switch (kind)
	{
		case FrameGraphPassKind::Raster:
		{
			RhiDiagnosticLabelColor passColor = {.Red = 76, .Green = 148, .Blue = 255};
			return passColor;
		}

		case FrameGraphPassKind::Compute:
		{
			RhiDiagnosticLabelColor passColor = {.Red = 255, .Green = 162, .Blue = 76};
			return passColor;
		}

		case FrameGraphPassKind::RayTracing:
		case FrameGraphPassKind::AccelerationStructureBuild:
		{
			RhiDiagnosticLabelColor passColor = {.Red = 238, .Green = 112, .Blue = 214};
			return passColor;
		}

		case FrameGraphPassKind::Transfer:
		{
			RhiDiagnosticLabelColor passColor = {.Red = 115, .Green = 204, .Blue = 122};
			return passColor;
		}

		case FrameGraphPassKind::ExternalProvider:
		{
			RhiDiagnosticLabelColor passColor = {.Red = 186, .Green = 128, .Blue = 255};
			return passColor;
		}
	}

	return {};
}

static std::string_view GetPassScopeLabel(const FrameGraphPass& pass) noexcept
{
	const bool bMarksPasses = CVarRendererDiagnosticMarkerVerbosity.Get() != RendererDiagnosticMarkerVerbosity::Off;
	const auto passScopeLabel = bMarksPasses || RhiRequiresBaselineDiagnosticScopes() ? std::string_view(pass.EventScopeLabel) : std::string_view();
	return passScopeLabel;
}

PassExecutionDiagnostics::PassExecutionDiagnostics(RhiCommandList& commandList, const FrameGraphPass& pass) noexcept :
	m_commandList(commandList),
	m_pass(pass),
	m_passScope(commandList, GetPassScopeLabel(pass), GetPassColor(pass.Kind))
{
}

ScopedGpuEvent PassExecutionDiagnostics::BeginGpuScope(std::string_view label) noexcept
{
	const std::string scopeLabel = EmitsDetailedMarkers(m_commandList) ? std::format("{}/{}", m_pass.EventScopeLabel, label) : std::string();
	const auto passColor = GetPassColor(m_pass.Kind);
	return ScopedGpuEvent(m_commandList, scopeLabel, passColor);
}

bool PassExecutionDiagnostics::EmitsDetailedMarkers(const RhiCommandList& commandList) noexcept
{
	const bool bEmitsDetailedMarkers = CVarRendererDiagnosticMarkerVerbosity.Get() == RendererDiagnosticMarkerVerbosity::Detailed && commandList.SupportsDiagnosticScopes();
	return bEmitsDetailedMarkers;
}
