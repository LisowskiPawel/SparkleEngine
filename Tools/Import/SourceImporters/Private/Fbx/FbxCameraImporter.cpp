#include "PCH.h"

#include "Fbx/FbxCameraImporter.h"

#include "Assimp/AssimpNodeTransformConverter.h"
#include "Core/Public/Diagnostics/Error.h"

#include <DirectXMath.h>

#include <cmath>
#include <format>
#include <limits>

float FbxCameraImporter::ResolveFovYRadians(const aiCamera& camera) noexcept
{
	return 2.0f * std::atan(std::tan(camera.mHorizontalFOV) / camera.mAspect);
}

void FbxCameraImporter::ImportCameras(const aiScene& scene, float sourceMetersPerUnit, ImportedScene& importedScene)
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

		ImportedCamera camera;
		camera.name = sourceCamera->mName.C_Str();
		camera.sourceNodeIndex = AssimpNodeTransformConverter::FindNodeIndex(scene, *node);
		camera.projectionKind = ImportedCameraProjectionKind::Perspective;
		camera.fovYRadians = ResolveFovYRadians(*sourceCamera);
		camera.nearZ = sourceCamera->mClipPlaneNear * sourceMetersPerUnit;
		camera.farZ = sourceCamera->mClipPlaneFar * sourceMetersPerUnit;
		if (camera.sourceNodeIndex == (std::numeric_limits<std::uint32_t>::max)())
		{
			throw Diagnostics::Error(std::format("FBX camera '{}' cannot be mapped to an engine camera.", camera.name));
		}

		// Undo Assimp's 2 * Position - LookAt rewrite before converting the attachment.
		const aiVector3D authoredDirection = sourceCamera->mPosition * 2.0f - sourceCamera->mLookAt;
		camera.worldTransform = AssimpNodeTransformConverter::BuildNodeAttachedOrientation(*node, sourceCamera->mPosition, authoredDirection, sourceCamera->mUp, sourceMetersPerUnit);

		importedScene.cameras.push_back(std::move(camera));
	}
}
