// Console variables that switch static and skinned meshes on or off.

#include "Scene/MeshRenderingSettings.h"

#include "Core/Public/Console/ConsoleVariable.h"

static ConsoleVariable<bool> CVarStaticMeshes("r.Scene.Meshes.Static", true, "Render static meshes in raster and ray-traced scene geometry.");
static ConsoleVariable<bool> CVarSkinnedMeshes("r.Scene.Meshes.Skinned", true, "Render skinned meshes in raster and ray-traced scene geometry.");

bool IsMeshRenderingEnabled(SceneMeshKind kind) noexcept
{
	switch (kind)
	{
		case SceneMeshKind::Static:
		{
			const bool bMeshRenderingEnabled = CVarStaticMeshes.Get();
			return bMeshRenderingEnabled;
		}

		case SceneMeshKind::Skeletal:
		{
			const bool bMeshRenderingEnabled = CVarSkinnedMeshes.Get();
			return bMeshRenderingEnabled;
		}
	}

	return false;
}
