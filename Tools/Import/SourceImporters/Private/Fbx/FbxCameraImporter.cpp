#include "Fbx/FbxCameraImporter.h"

#include "Assimp/AssimpGeometryImporter.h"
#include "Assimp/AssimpNodeTransformConverter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Types/ImportedSceneName.h"

#include <DirectXMath.h>

#include <cmath>
#include <format>
#include <limits>

float FbxCameraImporter::ResolveFovYRadians(const aiCamera& camera) noexcept
{
	return 2.0f * std::atan(std::tan(camera.mHorizontalFOV) / camera.mAspect);
}

void FbxCameraImporter::ImportCameras(const aiScene& scene, std::span<const aiNode* const> nodes, float sourceMetersPerUnit, ImportedScene& importedScene)
{
	importedScene.cameras.reserve(scene.mNumCameras);
	for (unsigned int cameraIndex = 0; cameraIndex < scene.mNumCameras; ++cameraIndex)
	{
		const aiCamera* sourceCamera = scene.mCameras[cameraIndex];
		const aiNode* node = sourceCamera != nullptr ? scene.mRootNode->FindNode(sourceCamera->mName) : nullptr;
		if (sourceCamera == nullptr || sourceCamera->mName.length == 0 || node == nullptr || sourceCamera->mOrthographicWidth != 0.0f)
		{
			throw Diagnostics::Error(std::format("FBX camera {} has incomplete source data or an unsupported projection.", cameraIndex));
		}

		Assets::CookedSceneCameraRecord camera;
		camera.projectionKind = Assets::CookedSceneCameraProjectionKind::Perspective;
		camera.sourceNodeIndex = AssimpGeometryImporter::FindSourceNodeIndex(nodes, *node);
		camera.fovYRadians = ResolveFovYRadians(*sourceCamera);
		camera.nearZ = sourceCamera->mClipPlaneNear * sourceMetersPerUnit;
		camera.farZ = sourceCamera->mClipPlaneFar * sourceMetersPerUnit;
		if (camera.sourceNodeIndex == (std::numeric_limits<std::uint32_t>::max)())
		{
			throw Diagnostics::Error(std::format("FBX camera '{}' cannot be mapped to an engine camera.", sourceCamera->mName.C_Str()));
		}

		// Undo Assimp's 2 * Position - LookAt rewrite before converting the attachment.
		const aiVector3D authoredDirection = sourceCamera->mPosition * 2.0f - sourceCamera->mLookAt;
		camera.worldTransform = AssimpNodeTransformConverter::BuildNodeAttachedOrientation(*node, sourceCamera->mPosition, authoredDirection, sourceCamera->mUp, sourceMetersPerUnit);

		WriteImportedSceneName(camera.name, sourceCamera->mName.C_Str(), "FBX camera", cameraIndex);
		importedScene.cameras.push_back(camera);
	}
}
