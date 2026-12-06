#pragma once

struct SceneAssetPayload;

namespace Assets
{
	struct CookedSceneManifest;
	class CookedAssetFileSet;

	namespace SceneAssetPayloadDecoder
	{
		void DecodeMetadata(const CookedSceneManifest& manifest, CookedAssetFileSet& files, bool bImportLights, SceneAssetPayload& payload);
	}
}
