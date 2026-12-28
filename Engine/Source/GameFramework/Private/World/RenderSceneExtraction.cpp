// Extracts what the renderer draws this frame from the world state.

#include "World/GameWorldState.h"

#include <utility>

static RenderViewCameraData BuildViewCamera(const CameraDesc& camera) noexcept
{
	const CameraNavigationState pose{camera.Position, camera.YawRadians, camera.PitchRadians};
	RenderViewCameraData viewCamera =
		{.WorldPosition = camera.Position, .WorldDirection = CameraNavigation::BuildDirection(pose), .FovYDegrees = camera.FovYDegrees, .NearZ = camera.NearZ, .FarZ = camera.FarZ};
	return viewCamera;
}

void GameWorldState::ExtractRenderFrame(RenderFrameSubmission& submission)
{
	RenderSceneUpdate& scene = submission.Scene;
	RenderSceneDelta& delta = scene.Structural;
	const auto sceneIdentity = static_cast<std::uint32_t>(delta.SceneGeneration);
	submission.Camera = BuildViewCamera(m_scene->Cameras.GetComponents()[m_scene->ActiveCamera].Description);
	scene.Dynamic.JointMatrices = m_animation.GetJointMatrices();
	ExtractLights(sceneIdentity, scene.Dynamic);
	ExtractMeshes(scene);

	const bool bSkyEdited = std::exchange(m_bSkyDirty, false);
	const bool bUpdateSky = delta.bResetScene || bSkyEdited;
	if (bUpdateSky)
	{
		delta.bSkyChanged = true;
		delta.Sky = m_scene->Sky;
	}

	if (delta.bResetScene)
	{
		delta.Materials = std::move(m_materials);
		delta.JointMatrixRanges = m_animation.TakeJointMatrixRanges();
	}
}

// Lights take the object slots after the meshes.
void GameWorldState::ExtractLights(std::uint32_t sceneIdentity, RenderSceneDynamicData& dynamic) const
{
	const std::span<const WorldLightReadData> lights = m_scene->Lights.GetComponents();
	const auto lightCount = lights.size();
	dynamic.Lights.reserve(lightCount);
	for (std::size_t index = 0; index < lights.size(); ++index)
	{
		const auto slot = static_cast<std::uint32_t>(m_meshBindings.size() + index);
		dynamic.Lights.push_back({RenderObjectId::FromParts(slot, sceneIdentity), lights[index].Description});
	}
}

// A scene reset creates every mesh; afterwards only the meshes that changed are sent.
void GameWorldState::ExtractMeshes(RenderSceneUpdate& scene)
{
	const std::span<const WorldMeshReadData> meshes = m_scene->Meshes.GetComponents();
	RenderSceneDelta& delta = scene.Structural;
	const auto sceneIdentity = static_cast<std::uint32_t>(delta.SceneGeneration);
	if (delta.bResetScene)
	{
		const auto meshCount = meshes.size();
		delta.Creates.reserve(meshCount);
		scene.Dynamic.Objects.reserve(meshes.size());
	}

	for (std::uint32_t index = 0; index < meshes.size(); ++index)
	{
		const WorldMeshReadData& mesh = meshes[index];
		const RenderObjectId object = RenderObjectId::FromParts(index, sceneIdentity);
		if (delta.bResetScene)
		{
			const MeshInstance& binding = m_meshBindings[index];
			const RenderObjectStaticData data{
				.Mesh = ImmutableRenderMeshHandle(mesh.MeshAssetId, sceneIdentity, m_meshResources[binding.MeshResourceIndex]),
				.Material = mesh.Material,
				.SkeletonAssetId = binding.SkeletonAssetId,
				.MeshKind = mesh.Kind};
			delta.Creates.push_back({object, data});
		}

		const bool bUpdateMesh = delta.bResetScene || m_meshChanged[index];
		if (bUpdateMesh)
		{
			RenderObjectDynamicData& dynamic = scene.Dynamic.Objects.emplace_back(RenderObjectDynamicData{.Object = object, .bVisible = mesh.bVisible});
			const auto& objectToWorldMatrix = mesh.LocalTransform.GetWorldMatrix();
			DirectX::XMStoreFloat4x4(&dynamic.ObjectToWorldMatrix, objectToWorldMatrix);
			m_meshChanged[index] = false;
		}
	}
}
