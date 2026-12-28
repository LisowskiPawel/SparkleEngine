// Console variables that select how the GBuffer is produced.

#include "Passes/GBuffer/GBufferSettings.h"

#include "Core/Public/Console/ConsoleVariable.h"

static ConsoleVariable<GBufferAlgorithm> CVarGBufferAlgorithm(
	"r.GBuffer.Algorithm",
	GBufferAlgorithm::Rasterized,
	"GBuffer algorithm: 0=rasterized, 1=ray tracing.",
	ConsoleVariableScope::UserSetting);

GBufferAlgorithm GetGBufferAlgorithm() noexcept
{
	auto gBufferAlgorithm = CVarGBufferAlgorithm.Get();
	return gBufferAlgorithm;
}
