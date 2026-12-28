// The indirect lighting settings: whether there is any, and which light paths ReSTIR reuses.

#include "Passes/Lighting/Restir/Indirect/IndirectLightingSettings.h"

#include "Core/Public/Hash/FnvHash.h"
#include "Passes/Lighting/PathTracing/PathLightingSettings.h"

// Reuse shows less noise in one frame but correlates frames and pixels, which a denoiser that accumulates over time cannot
// average away again. Both are for viewing single frames.
ConsoleVariable<bool> CVarRestirIndirectTemporalReuse(
	"r.RayTracing.Restir.Indirect.TemporalReuse",
	false,
	"Reuse the previous frame's indirect paths: less noise in one frame, slower convergence over many.");
ConsoleVariable<bool> CVarRestirIndirectSpatialReuse(
	"r.RayTracing.Restir.Indirect.SpatialReuse",
	false,
	"Reuse neighboring pixels' indirect paths: less noise in one frame, slower convergence over many.");

bool IsIndirectLightingEnabled() noexcept
{
	return CVarIndirectDiffuse.Get() || CVarIndirectSpecular.Get();
}

std::uint64_t AppendIndirectLightingHistoryInvalidationHash(std::uint64_t hash) noexcept
{
	hash = AppendPathLightingHistoryInvalidationHash(hash);
	hash = Hash::ContinueFnv1a64Value(hash, CVarRestirIndirectTemporalReuse.Get());
	return Hash::ContinueFnv1a64Value(hash, CVarRestirIndirectSpatialReuse.Get());
}
