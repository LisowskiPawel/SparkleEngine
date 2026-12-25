#pragma once

#include "RHI/Public/Commands/RhiCommandList.h"

#include <string_view>

class ScopedGpuEvent final
{
public:
	ScopedGpuEvent() noexcept = default;
	ScopedGpuEvent(RhiCommandList& commands, std::string_view label, RhiDiagnosticLabelColor color = {}) noexcept;
	~ScopedGpuEvent() noexcept;

	ScopedGpuEvent(const ScopedGpuEvent&) = delete;
	ScopedGpuEvent& operator=(const ScopedGpuEvent&) = delete;
	ScopedGpuEvent(ScopedGpuEvent&& other) noexcept;
	ScopedGpuEvent& operator=(ScopedGpuEvent&& other) noexcept;

private:
	void Reset() noexcept;

	RhiCommandList* m_commands = nullptr;
};
