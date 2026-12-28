// A GPU debugger scope that lasts as long as the object.

#pragma once

#include "RHI/Public/Commands/RhiCommandList.h"

#include <string_view>

class ScopedGpuEvent final
{
public:
	// An empty label opens no scope.
	ScopedGpuEvent(RhiCommandList& commandList, std::string_view label, RhiDiagnosticLabelColor color) noexcept;
	~ScopedGpuEvent() noexcept;

	ScopedGpuEvent(const ScopedGpuEvent&) = delete;
	ScopedGpuEvent& operator=(const ScopedGpuEvent&) = delete;
	ScopedGpuEvent(ScopedGpuEvent&&) = delete;
	ScopedGpuEvent& operator=(ScopedGpuEvent&&) = delete;

private:
	RhiCommandList& m_commandList;
	bool m_bOpen;
};
