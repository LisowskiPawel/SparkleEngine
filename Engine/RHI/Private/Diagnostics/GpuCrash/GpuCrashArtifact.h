#pragma once

#include <cstdint>

enum class RhiGpuCrashArtifactKind : std::uint8_t
{
	Dump,
	ShaderDebugInfo,
	ShaderIdentity,
	NativeDiagnostics
};

struct RhiGpuCrashArtifactId final
{
	RhiGpuCrashArtifactKind Kind = RhiGpuCrashArtifactKind::Dump;
	std::uint64_t Low = 0;
	std::uint64_t High = 0;
};
