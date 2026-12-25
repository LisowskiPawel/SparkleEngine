#include "FrameGraph/Execution/ScopedGpuEvent.h"

#include "RHI/Public/Commands/RhiCommandList.h"

#include <utility>

ScopedGpuEvent::ScopedGpuEvent(RhiCommandList& commands, std::string_view label, RhiDiagnosticLabelColor color) noexcept
{
	if (label.empty() || !commands.SupportsDiagnosticScopes())
	{
		return;
	}

	commands.BeginDiagnosticScope(label, color);
	m_commands = &commands;
}

ScopedGpuEvent::~ScopedGpuEvent() noexcept
{
	Reset();
}

ScopedGpuEvent::ScopedGpuEvent(ScopedGpuEvent&& other) noexcept :
	m_commands(std::exchange(other.m_commands, nullptr))
{
}

ScopedGpuEvent& ScopedGpuEvent::operator=(ScopedGpuEvent&& other) noexcept
{
	if (this != &other)
	{
		Reset();
		m_commands = std::exchange(other.m_commands, nullptr);
	}

	return *this;
}

void ScopedGpuEvent::Reset() noexcept
{
	if (m_commands != nullptr)
	{
		m_commands->EndDiagnosticScope();
		m_commands = nullptr;
	}
}
