// Tracks the two highest material IDs, matching RTXPT's ordering for equal priorities.

#pragma once

#include "/Engine/BRDF/DielectricInterface.hlsli"
#include "/Engine/Resources/MaterialShaderData.hlsli"

struct RayMedium
{
	static const uint kNoMaterial = 0xffffffffu;

	uint ActiveMaterialSlot;
	uint OverlappingMaterialSlot;

	bool IsAir()
	{
		const bool bAir = ActiveMaterialSlot == kNoMaterial;
		return bAir;
	}

	float IndexOfRefraction()
	{
		const bool bIsAir = IsAir();
		if (bIsAir)
		{
			return 1.0f;
		}

		const float indexOfRefraction = DielectricInterface::IndexOfRefraction(SceneMaterials[ActiveMaterialSlot].F0);
		return indexOfRefraction;
	}

	void Enter(uint materialSlot)
	{
		const bool bBecomesActive = IsAir() || materialSlot > ActiveMaterialSlot;
		if (bBecomesActive)
		{
			OverlappingMaterialSlot = ActiveMaterialSlot;
			ActiveMaterialSlot = materialSlot;
		}
		else
		{
			const bool bKeepOverlap = OverlappingMaterialSlot == kNoMaterial || materialSlot > OverlappingMaterialSlot;
			if (bKeepOverlap)
			{
				OverlappingMaterialSlot = materialSlot;
			}
		}
	}

	void Leave(uint materialSlot)
	{
		const bool bIsActive = materialSlot == ActiveMaterialSlot;
		if (bIsActive)
		{
			ActiveMaterialSlot = OverlappingMaterialSlot;
			OverlappingMaterialSlot = kNoMaterial;
		}
		else
		{
			const bool bIsOverlapping = materialSlot == OverlappingMaterialSlot;
			if (bIsOverlapping)
			{
				OverlappingMaterialSlot = kNoMaterial;
			}
		}
	}

	void CrossBoundary(uint materialSlot, bool bEntering)
	{
		if (bEntering)
		{
			Enter(materialSlot);
		}
		else
		{
			Leave(materialSlot);
		}
	}
};

static const RayMedium Air = {RayMedium::kNoMaterial, RayMedium::kNoMaterial};
