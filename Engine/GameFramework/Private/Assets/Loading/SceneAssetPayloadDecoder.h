#pragma once

namespace Assets
{
	struct SceneLoadPackage;
	struct CookedSceneManifest;
	class CookedAssetFileSet;

	namespace SceneAssetPayloadDecoder
	{
		void DecodeMetadata(const CookedSceneManifest& manifest, CookedAssetFileSet& files, bool bImportLights, SceneLoadPackage& payload);
	}
}
