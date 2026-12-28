// The settings of the light paths, shared by every pass that traces them.

#include "Passes/Lighting/PathTracing/PathLightingSettings.h"

#include "Core/Public/Hash/FnvHash.h"

ConsoleVariable<bool> CVarIndirectDiffuse("r.Lighting.Indirect.Diffuse", true, "Evaluate primary indirect diffuse lighting.");
ConsoleVariable<bool> CVarIndirectSpecular("r.Lighting.Indirect.Specular", true, "Evaluate primary indirect specular lighting.");
ConsoleVariable<bool> CVarIndirectShadows("r.Lighting.Shadows.Indirect", true, "Trace the shadow rays of light paths and of all light on transparent surfaces.");
ConsoleVariable<std::uint32_t> CVarPathBounceCount(
	"r.Lighting.PathTracing.MaxBounces",
	8u,
	"Longest indirect path, in bounces. Eight keep all but a fraction of a percent of the light in enclosed scenes.");

bool IsIndirectLightingEnabled() noexcept
{
	const bool bIndirectLightingEnabled = CVarIndirectDiffuse.Get() || CVarIndirectSpecular.Get();
	return bIndirectLightingEnabled;
}

std::uint64_t AppendPathLightingHistoryInvalidationHash(std::uint64_t hash) noexcept
{
	const bool bIndirectDiffuse = CVarIndirectDiffuse.Get();
	hash = Hash::ContinueFnv1a64Value(hash, bIndirectDiffuse);

	const bool bIndirectSpecular = CVarIndirectSpecular.Get();
	hash = Hash::ContinueFnv1a64Value(hash, bIndirectSpecular);

	const bool bIndirectShadows = CVarIndirectShadows.Get();
	hash = Hash::ContinueFnv1a64Value(hash, bIndirectShadows);

	const std::uint32_t bounceCount = CVarPathBounceCount.Get();
	const std::uint64_t appendPathLightingHistoryInvalidationHash = Hash::ContinueFnv1a64Value(hash, bounceCount);
	return appendPathLightingHistoryInvalidationHash;
}
