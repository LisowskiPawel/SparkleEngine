// The direct lighting settings: which lobes of a surface direct light is evaluated for and how ReSTIR reuses its light samples.

#include "Passes/Lighting/Restir/Direct/DirectLightingSettings.h"

#include "Core/Public/Hash/FnvHash.h"

ConsoleVariable<bool> CVarDirectDiffuse("r.Lighting.Direct.Diffuse", true, "Evaluate direct diffuse lighting.");
ConsoleVariable<bool> CVarDirectSpecular("r.Lighting.Direct.Specular", true, "Evaluate direct specular lighting.");
ConsoleVariable<bool> CVarDirectSubsurface("r.Lighting.Direct.Subsurface", true, "Evaluate direct subsurface lighting.");
ConsoleVariable<bool> CVarRestirDirectTemporalReuse(
	"r.RayTracing.Restir.Direct.TemporalReuse",
	false,
	"Reuse the previous frame's light samples: less noise in one frame, slower convergence over many.");
ConsoleVariable<bool> CVarRestirDirectSpatialReuse("r.RayTracing.Restir.Direct.SpatialReuse", true, "Reuse neighboring pixels' light samples: less noise in one frame, slower convergence over many.");

bool IsDirectLightingEnabled() noexcept
{
	return CVarDirectDiffuse.Get() || CVarDirectSpecular.Get() || CVarDirectSubsurface.Get();
}

std::uint64_t AppendDirectLightingHistoryInvalidationHash(std::uint64_t hash) noexcept
{
	hash = Hash::ContinueFnv1a64Value(hash, CVarDirectDiffuse.Get());
	hash = Hash::ContinueFnv1a64Value(hash, CVarDirectSpecular.Get());
	hash = Hash::ContinueFnv1a64Value(hash, CVarDirectSubsurface.Get());
	hash = Hash::ContinueFnv1a64Value(hash, CVarRestirDirectTemporalReuse.Get());
	return Hash::ContinueFnv1a64Value(hash, CVarRestirDirectSpatialReuse.Get());
}
