// What a pass receives while it records: its command list, its diagnostics and the frame's resources.

#pragma once

class FrameGraphPassResources;
class PassExecutionDiagnostics;
class RhiCommandList;

struct PassCommandContext final
{
	RhiCommandList& CommandList;
	PassExecutionDiagnostics& Diagnostics;
	const FrameGraphPassResources& Resources;
};
