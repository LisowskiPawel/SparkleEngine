// NVIDIA RTXPT 303b408ab8, BSDFs/InteriorList.hlsli and PathTracerNestedDielectrics.hlsli.
// Sparkle stores two plain material slots. If a third enters, the lowest priority is lost. RTXPT ignores the newcomer.

#pragma once

#include "/Engine/BRDF/DielectricInterface.hlsli"
#include "/Engine/Resources/MaterialShaderData.hlsli"

struct RayMedium
{
	static const uint kNoMaterial = 0xffffffffu;
	uint ActiveMaterialSlot;
	uint OverlappingMaterialSlot;

	bool IsAir() { return ActiveMaterialSlot == kNoMaterial; }

	float IndexOfRefraction()
	{
		if (IsAir())
		{
			return 1.0f;
		}
		return DielectricInterface::IndexOfRefraction(SceneMaterials[ActiveMaterialSlot].F0);
	}

	// Absorption only, from RTXPT Utils/HomogeneousVolumeSampler.hlsli, evalTransmittance.
	float3 Transmittance(float distance)
	{
		if (IsAir())
		{
			return 1.0f.xxx;
		}
		return exp(-SceneMaterials[ActiveMaterialSlot].VolumeExtinction * distance);
	}

	// Falcor eb540f6748, MaterialData.slang and InteriorList.slang. Authored zero wins and air ranks last.
	// In Bistro, glass (5) takes precedence over ice (4) and wine (1).
	static uint Priority(uint materialSlot)
	{
		if (materialSlot == kNoMaterial)
		{
			return 0u;
		}
		const uint nestedPriority = SceneMaterials[materialSlot].nestedPriority;
		return nestedPriority == 0u ? 15u : nestedPriority;
	}

	// Break ties by material ID so entry order does not matter.
	static bool Outranks(uint materialSlot, uint otherSlot)
	{
		const uint priority = Priority(materialSlot);
		const uint otherPriority = Priority(otherSlot);
		return priority == otherPriority ? materialSlot > otherSlot : priority > otherPriority;
	}

	// Hidden crossings still change which material the ray can return to. Only visible boundaries bend the ray.
	bool CrossBoundary(uint materialSlot, bool bEntering)
	{
		const bool bVisible = Priority(materialSlot) >= Priority(ActiveMaterialSlot);
		if (bEntering)
		{
			if (Outranks(materialSlot, ActiveMaterialSlot))
			{
				OverlappingMaterialSlot = ActiveMaterialSlot;
				ActiveMaterialSlot = materialSlot;
			}
			else if (Outranks(materialSlot, OverlappingMaterialSlot))
			{
				OverlappingMaterialSlot = materialSlot;
			}
		}
		else if (materialSlot == ActiveMaterialSlot)
		{
			ActiveMaterialSlot = OverlappingMaterialSlot;
			OverlappingMaterialSlot = kNoMaterial;
		}
		else if (materialSlot == OverlappingMaterialSlot)
		{
			OverlappingMaterialSlot = kNoMaterial;
		}
		return bVisible;
	}
};

static const RayMedium Air = {RayMedium::kNoMaterial, RayMedium::kNoMaterial};
