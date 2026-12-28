// A GPU debugger scope that lasts as long as the object.

#include "FrameGraph/Execution/ScopedGpuEvent.h"

ScopedGpuEvent::ScopedGpuEvent(RhiCommandList& commandList, std::string_view label, RhiDiagnosticLabelColor color) noexcept :
	m_commandList(commandList),
	m_bOpen(!label.empty() && commandList.SupportsDiagnosticScopes())
{
	if (m_bOpen)
	{
		m_commandList.BeginDiagnosticScope(label, color);
	}
}

ScopedGpuEvent::~ScopedGpuEvent() noexcept
{
	if (m_bOpen)
	{
		m_commandList.EndDiagnosticScope();
	}
}
