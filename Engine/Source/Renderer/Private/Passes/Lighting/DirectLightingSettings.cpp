// The surface lobes evaluated under direct light.

#include "Passes/Lighting/DirectLightingSettings.h"

#include "Core/Public/Hash/FnvHash.h"

ConsoleVariable<bool> CVarDirectDiffuse("r.Lighting.Direct.Diffuse", true, "Evaluate direct diffuse lighting.");
ConsoleVariable<bool> CVarDirectSpecular("r.Lighting.Direct.Specular", true, "Evaluate direct specular lighting.");
ConsoleVariable<bool> CVarDirectSubsurface("r.Lighting.Direct.Subsurface", true, "Evaluate direct subsurface lighting.");

bool IsDirectLightingEnabled() noexcept
{
	const bool bHasDiffuseOrSpecular = CVarDirectDiffuse.Get() || CVarDirectSpecular.Get();
	return bHasDiffuseOrSpecular || CVarDirectSubsurface.Get();
}

std::uint64_t AppendDirectLightingHistoryInvalidationHash(std::uint64_t hash) noexcept
{
	const bool bDirectDiffuse = CVarDirectDiffuse.Get();
	hash = Hash::ContinueFnv1a64Value(hash, bDirectDiffuse);

	const bool bDirectSpecular = CVarDirectSpecular.Get();
	hash = Hash::ContinueFnv1a64Value(hash, bDirectSpecular);

	const bool bDirectSubsurface = CVarDirectSubsurface.Get();
	return Hash::ContinueFnv1a64Value(hash, bDirectSubsurface);
}
