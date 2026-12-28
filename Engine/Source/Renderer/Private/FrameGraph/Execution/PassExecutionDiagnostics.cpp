// The GPU debugger scopes of one pass: the pass scope itself and the named scopes a pass opens inside it.

#include "FrameGraph/Execution/PassExecutionDiagnostics.h"

#include "FrameGraph/Compiler/FrameGraphPlan.h"
#include "FrameGraph/Execution/FrameGraphExecutionSettings.h"
#include "RHI/Public/Diagnostics/RhiGpuCrash.h"

#include <format>
#include <string>

static RhiDiagnosticLabelColor GetPassColor(FrameGraphPassKind kind) noexcept
{
	switch (kind)
	{
		case FrameGraphPassKind::Raster:
			return {.Red = 76, .Green = 148, .Blue = 255};
		case FrameGraphPassKind::Compute:
			return {.Red = 255, .Green = 162, .Blue = 76};
		case FrameGraphPassKind::RayTracing:
		case FrameGraphPassKind::AccelerationStructureBuild:
			return {.Red = 238, .Green = 112, .Blue = 214};
		case FrameGraphPassKind::Transfer:
			return {.Red = 115, .Green = 204, .Blue = 122};
		case FrameGraphPassKind::ExternalProvider:
			return {.Red = 186, .Green = 128, .Blue = 255};
	}
	return {};
}

static std::string_view GetPassScopeLabel(const FrameGraphPass& pass) noexcept
{
	const bool bMarksPasses = CVarRendererDiagnosticMarkerVerbosity.Get() != RendererDiagnosticMarkerVerbosity::Off;
	return bMarksPasses || RhiRequiresBaselineDiagnosticScopes() ? std::string_view(pass.EventScopeLabel) : std::string_view();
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
	return ScopedGpuEvent(m_commandList, scopeLabel, GetPassColor(m_pass.Kind));
}

bool PassExecutionDiagnostics::EmitsDetailedMarkers(const RhiCommandList& commandList) noexcept
{
	return CVarRendererDiagnosticMarkerVerbosity.Get() == RendererDiagnosticMarkerVerbosity::Detailed && commandList.SupportsDiagnosticScopes();
}
