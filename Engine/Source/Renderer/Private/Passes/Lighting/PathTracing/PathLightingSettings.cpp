// The settings of the light paths, shared by every pass that traces them.

#include "Passes/Lighting/PathTracing/PathLightingSettings.h"

#include "Core/Public/Hash/FnvHash.h"

ConsoleVariable<bool> CVarIndirectDiffuse("r.Lighting.Indirect.Diffuse", true, "Evaluate primary indirect diffuse lighting.");
ConsoleVariable<bool> CVarIndirectSpecular("r.Lighting.Indirect.Specular", true, "Evaluate primary indirect specular lighting.");
ConsoleVariable<bool> CVarIndirectShadows("r.Lighting.Shadows.Indirect", true, "Trace the shadow rays of light paths and of all light on transparent surfaces.");
ConsoleVariable<std::uint32_t> CVarPathBounceCount(
	"r.RayTracing.Restir.Indirect.Bounces",
	8u,
	"Longest indirect path, in bounces. Eight keep all but a fraction of a percent of the light in enclosed scenes.");

std::uint64_t AppendPathLightingHistoryInvalidationHash(std::uint64_t hash) noexcept
{
	hash = Hash::ContinueFnv1a64Value(hash, CVarIndirectDiffuse.Get());
	hash = Hash::ContinueFnv1a64Value(hash, CVarIndirectSpecular.Get());
	hash = Hash::ContinueFnv1a64Value(hash, CVarIndirectShadows.Get());
	return Hash::ContinueFnv1a64Value(hash, CVarPathBounceCount.Get());
}
