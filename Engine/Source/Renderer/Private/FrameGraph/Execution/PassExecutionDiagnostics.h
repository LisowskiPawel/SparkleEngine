#pragma once

#include "FrameGraph/Execution/ScopedGpuEvent.h"

#include "FrameGraph/FrameGraphPassKind.h"

#include <string>
#include <string_view>

class PassExecutionDiagnostics final
{
public:
	PassExecutionDiagnostics(RhiCommandList& commands, std::string_view passScopeLabel, FrameGraphPassKind passKind) noexcept;

	ScopedGpuEvent BeginPassGpuScope() noexcept;
	ScopedGpuEvent BeginGpuScope(std::string_view label) noexcept;

	static bool EmitsDetailedMarkers(const RhiCommandList& commands) noexcept;

private:
	static RhiDiagnosticLabelColor GetPassEventColor(FrameGraphPassKind passKind) noexcept;

	RhiCommandList& m_commands;
	// The compiled plan owns the label until recording has joined.
	std::string_view m_passScopeLabel;
	RhiDiagnosticLabelColor m_passColor = {};
};
