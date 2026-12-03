#pragma once

#include "Assets/SceneAssetPayload.h"

namespace Assets
{
	struct LoadedSceneManifest;
	class CookedAssetFileSet;

	namespace SceneAssetPayloadDecoder
	{
		void DecodeMetadata(const LoadedSceneManifest& manifest, CookedAssetFileSet& files, bool bImportLights, SceneAssetPayload& payload);
	}
}
