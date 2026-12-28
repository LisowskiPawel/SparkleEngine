// The GPU debugger scopes of one pass: the pass scope itself and the named scopes a pass opens inside it.

#pragma once

#include "FrameGraph/Execution/ScopedGpuEvent.h"

#include <string_view>

struct FrameGraphPass;

class PassExecutionDiagnostics final
{
public:
	PassExecutionDiagnostics(RhiCommandList& commandList, const FrameGraphPass& pass) noexcept;

	ScopedGpuEvent BeginGpuScope(std::string_view label) noexcept;

	static bool EmitsDetailedMarkers(const RhiCommandList& commandList) noexcept;

private:
	RhiCommandList& m_commandList;
	const FrameGraphPass& m_pass;
	ScopedGpuEvent m_passScope;
};
