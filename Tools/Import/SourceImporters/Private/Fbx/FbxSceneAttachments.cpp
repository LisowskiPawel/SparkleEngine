#include "Fbx/FbxSceneAttachments.h"

#include "Assimp/AssimpGeometryImporter.h"
#include "Assimp/AssimpNodeTransformConverter.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Math/WorldCoordinateSystem.h"
#include "Types/ImportedSceneName.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>

static float ResolveFovYRadians(const aiCamera& camera) noexcept
{
	return 2.0f * std::atan(std::tan(camera.mHorizontalFOV) / camera.mAspect);
}

static void ImportCameras(const aiScene& scene, std::span<const AssimpSceneNode> nodes, float sourceMetersPerUnit, ImportedScene& importedScene)
{
	importedScene.cameras.reserve(scene.mNumCameras);
	for (unsigned int cameraIndex = 0; cameraIndex < scene.mNumCameras; ++cameraIndex)
	{
		const aiCamera* sourceCamera = scene.mCameras[cameraIndex];
		if (sourceCamera == nullptr || sourceCamera->mName.length == 0 || sourceCamera->mOrthographicWidth != 0.0f)
		{
			throw Diagnostics::Error(std::format("FBX camera {} has incomplete source data or an unsupported projection.", cameraIndex));
		}

		Assets::CookedSceneCameraRecord camera;
		camera.projectionKind = Assets::CookedSceneCameraProjectionKind::Perspective;
		camera.sourceNodeIndex = AssimpGeometryImporter::FindSourceNodeIndex(nodes, sourceCamera->mName);
		camera.fovYRadians = ResolveFovYRadians(*sourceCamera);
		camera.nearZ = sourceCamera->mClipPlaneNear * sourceMetersPerUnit;
		camera.farZ = sourceCamera->mClipPlaneFar * sourceMetersPerUnit;
		if (camera.sourceNodeIndex == (std::numeric_limits<std::uint32_t>::max)())
		{
			throw Diagnostics::Error(std::format("FBX camera '{}' cannot be mapped to an engine camera.", sourceCamera->mName.C_Str()));
		}

		// Undo Assimp's 2 * Position - LookAt rewrite before converting the attachment.
		const aiVector3D authoredDirection = sourceCamera->mPosition * 2.0f - sourceCamera->mLookAt;
		camera.worldTransform = AssimpNodeTransformConverter::BuildNodeAttachedOrientation(
		    nodes[camera.sourceNodeIndex].WorldTransform,
		    sourceCamera->mPosition,
		    authoredDirection,
		    sourceCamera->mUp,
		    sourceMetersPerUnit);

		WriteImportedSceneName(camera.name, sourceCamera->mName.C_Str(), "FBX camera", cameraIndex);
		importedScene.cameras.push_back(camera);
	}
}

static SceneLightKind ReadLightKind(aiLightSourceType type) noexcept
{
	switch (type)
	{
		case aiLightSource_DIRECTIONAL:
			return SceneLightKind::Directional;
		case aiLightSource_POINT:
			return SceneLightKind::Point;
		case aiLightSource_SPOT:
			return SceneLightKind::Spot;
		case aiLightSource_AREA:
			return SceneLightKind::Rect;
		default:
			return SceneLightKind::Unknown;
	}
}

static void ApplyPhotometry(const aiLight& source, float metersPerUnit, Assets::CookedSceneLightRecord& light)
{
	const float peak = std::max({source.mColorDiffuse.r, source.mColorDiffuse.g, source.mColorDiffuse.b});
	if (peak > 0.0f)
	{
		light.color = {source.mColorDiffuse.r / peak, source.mColorDiffuse.g / peak, source.mColorDiffuse.b / peak};
	}
	else
	{
		light.color = {};
	}
	light.illuminance = 0.0f;
	light.luminousIntensity = 0.0f;
	light.luminance = 0.0f;
	light.distanceAttenuationCoefficients = {};
	switch (light.kind)
	{
		case SceneLightKind::Directional:
			light.illuminance = peak;
			break;
		case SceneLightKind::Point:
		case SceneLightKind::Spot:
			light.luminousIntensity = peak;
			light.distanceAttenuationCoefficients = {source.mAttenuationConstant, source.mAttenuationLinear / metersPerUnit, source.mAttenuationQuadratic / (metersPerUnit * metersPerUnit)};
			break;
		case SceneLightKind::Rect:
			light.luminance = peak;
			break;
		case SceneLightKind::Unknown:
			break;
	}
}

static void ApplyWorldPose(const aiLight& source, const aiMatrix4x4& nodeWorldTransform, float metersPerUnit, Assets::CookedSceneLightRecord& light)
{
	using namespace DirectX;
	light.worldTransform = light.kind == SceneLightKind::Point
	    ? AssimpNodeTransformConverter::BuildNodeAttachedTranslation(nodeWorldTransform, source.mPosition, metersPerUnit)
	    : AssimpNodeTransformConverter::BuildNodeAttachedOrientation(nodeWorldTransform, source.mPosition, source.mDirection, source.mUp, metersPerUnit);
	const XMMATRIX world = XMLoadFloat4x4(&light.worldTransform);
	const auto direction = XMVector3TransformNormal(XMVectorSet(WorldCoordinates::kForwardX, WorldCoordinates::kForwardY, WorldCoordinates::kForwardZ, 0.0f), world);
	const auto tangent = XMVector3TransformNormal(XMVectorSet(WorldCoordinates::kRightX, WorldCoordinates::kRightY, WorldCoordinates::kRightZ, 0.0f), world);
	XMStoreFloat3(&light.direction, XMVector3Normalize(direction));
	XMStoreFloat3(&light.tangent, XMVector3Normalize(tangent));
}

static void ImportLights(const aiScene& scene, std::span<const AssimpSceneNode> nodes, float sourceMetersPerUnit, ImportedScene& importedScene)
{
	importedScene.lights.reserve(scene.mNumLights);
	for (unsigned int lightIndex = 0; lightIndex < scene.mNumLights; ++lightIndex)
	{
		const aiLight* sourceLight = scene.mLights[lightIndex];
		const SceneLightKind kind = sourceLight ? ReadLightKind(sourceLight->mType) : SceneLightKind::Unknown;
		const bool bHasName = sourceLight && sourceLight->mName.length != 0;
		if (!bHasName || kind == SceneLightKind::Unknown)
		{
			throw Diagnostics::Error(std::format("FBX light {} has incomplete source data or an unsupported kind.", lightIndex));
		}

		Assets::CookedSceneLightRecord light;
		light.kind = kind;
		light.sourceNodeIndex = AssimpGeometryImporter::FindSourceNodeIndex(nodes, sourceLight->mName);
		light.innerAngleRadians = sourceLight->mAngleInnerCone;
		light.outerAngleRadians = sourceLight->mAngleOuterCone;
		light.width = sourceLight->mSize.x * sourceMetersPerUnit;
		light.height = sourceLight->mSize.y * sourceMetersPerUnit;
		if (light.sourceNodeIndex == (std::numeric_limits<std::uint32_t>::max)())
		{
			throw Diagnostics::Error(std::format("FBX light '{}' has no source node index.", sourceLight->mName.C_Str()));
		}
		ApplyPhotometry(*sourceLight, sourceMetersPerUnit, light);
		ApplyWorldPose(*sourceLight, nodes[light.sourceNodeIndex].WorldTransform, sourceMetersPerUnit, light);
		WriteImportedSceneName(light.name, sourceLight->mName.C_Str(), "FBX light", lightIndex);
		light.flags = Assets::kCookedSceneLightVisible;
		importedScene.lights.push_back(light);
	}
}

void ImportFbxSceneAttachments(const aiScene& source, std::span<const AssimpSceneNode> nodes, float sourceMetersPerUnit, ImportedScene& scene)
{
	ImportCameras(source, nodes, sourceMetersPerUnit, scene);
	ImportLights(source, nodes, sourceMetersPerUnit, scene);
}
