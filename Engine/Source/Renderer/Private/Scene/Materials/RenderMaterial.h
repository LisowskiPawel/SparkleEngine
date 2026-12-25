// A scene material as draw and trace passes classify it.
#pragma once

#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "Assets/Public/Scene/Materials/AlphaMode.h"

struct RenderMaterial
{
	AlphaMode alphaMode = AlphaMode::Opaque;
	bool bDoubleSided = false;
	RhiDescriptorTableHandle rasterTextureTable = {};
};
