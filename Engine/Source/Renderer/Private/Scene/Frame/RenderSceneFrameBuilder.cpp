// Derives the scene one frame renders from the render thread's scene.

#include "Scene/Frame/RenderSceneFrameBuilder.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Meshes/GpuMesh.h"
#include "Meshes/GpuMeshCache.h"
#include "Scene/Frame/RenderSceneFrame.h"
#include "Scene/Frame/RenderSceneFrameLights.h"
#include "Scene/MeshRenderingSettings.h"
#include "Scene/RenderScene.h"
#include "Scene/SkySettings.h"
#include "Textures/GpuTexture.h"
#include "Textures/TextureCache.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderSceneFrameBuilderLogger, "Renderer.RenderSceneFrameBuilder");

RenderSceneFrameBuilder::RenderSceneFrameBuilder(const TaskLanes& tasks, const GpuMeshCache& meshes, const TextureCache& textures) noexcept :
	m_tasks(tasks),
	m_meshes(meshes),
	m_textures(textures)
{
}

static RenderSkyImage ResolveSkyImage(const SkyImage& image, const TextureCache& textures)
{
	const GpuTexture* texture = textures.ResolveTextureOrDefault(image.TexturePath, DefaultTexture::Sky);
	const bool bMissingTexture = texture == nullptr || !*texture;
	if (bMissingTexture)
	{
		Diagnostics::Fatal(g_renderSceneFrameBuilderLogger, __FILE__, __LINE__, "Scene sky texture is unavailable.");
	}

	RenderSkyImage skyImage = {.Texture = texture, .Luminance = image.Luminance, .RotationRadians = image.RotationRadians};
	return skyImage;
}

static RenderSky ResolveSky(const RenderScene& scene, const TextureCache& textures)
{
	static const SceneSkyDesc defaultSky;
	const SceneSkyDesc& sky = scene.GetDrawnSky() ? *scene.GetDrawnSky() : defaultSky;
	const RenderSkyImage image = ResolveSkyImage(sky.Image, textures);
	const RenderSkyImage secondImage = ResolveSkyImage(sky.SecondImage, textures);
	const bool bDrawable = sky.bEnabled && !scene.IsFirstSkyLoading();
	RenderSky resolvedSky = {
		.Image = image,
		.SecondImage = secondImage,
		.Color = sky.Color,
		.RotationRadians = sky.RotationRadians,
		.PreviousRotationRadians = scene.GetRenderedSkyRotation().value_or(sky.RotationRadians),
		.bEnabled = bDrawable && IsSkyRenderingEnabled()};
	return resolvedSky;
}

static std::uint32_t ResolveMaterialSlot(MaterialHandle material, const RenderMaterialTable& materials)
{
	const bool bCurrentHandle = material.IsValid() && material.GetGeneration() == materials.Generation;
	const bool bInvalidMaterial = !bCurrentHandle || material.GetIndex() >= materials.Values.size();
	if (bInvalidMaterial)
	{
		Diagnostics::Fatal(g_renderSceneFrameBuilderLogger, __FILE__, __LINE__, "Render object references an invalid material handle.");
	}

	const std::uint32_t materialSlot = material.GetIndex();
	return materialSlot;
}

static void GatherMeshInstances(const RenderScene& scene, const GpuMeshCache& meshes, const GpuMaterialTable& materialTable, std::vector<MeshInstance>& instances)
{
	const std::span<const RenderMaterial> materials = materialTable.GetMaterials();
	instances.clear();
	for (const RenderPrimitive& primitive : scene.GetPrimitives())
	{
		const bool bSkipPrimitive = !primitive.Dynamic.bVisible || !IsMeshRenderingEnabled(primitive.Static.MeshKind);
		if (bSkipPrimitive)
		{
			continue;
		}

		// A mesh that is still being uploaded joins the frame once the GPU holds it.
		const GpuMesh* mesh = meshes.Resolve(primitive.GpuMesh);
		const bool bMissingMesh = mesh == nullptr;
		if (bMissingMesh)
		{
			continue;
		}

		const auto& sceneMaterials = scene.GetMaterials();
		const std::uint32_t materialSlot = ResolveMaterialSlot(primitive.Static.Material, sceneMaterials);
		const DirectX::XMMATRIX objectToWorld = DirectX::XMLoadFloat4x4(&primitive.Dynamic.ObjectToWorldMatrix);
		const auto determinant = DirectX::XMMatrixDeterminant(objectToWorld);
		const float volumeScale = DirectX::XMVectorGetX(determinant);
		instances.push_back(
			{.Object = primitive.Object,
				.Mesh = primitive.GpuMesh,
				.MeshKind = primitive.Static.MeshKind,
				.MaterialSlot = materialSlot,
				.SkeletonAssetId = primitive.Static.SkeletonAssetId,
				.ObjectToWorldMatrix = primitive.Dynamic.ObjectToWorldMatrix,
				.PreviousObjectToWorldMatrix = primitive.RenderedObjectToWorldMatrix.value_or(primitive.Dynamic.ObjectToWorldMatrix),
				.LocalBoundsMin = mesh->GetLocalBounds().Min,
				.LocalBoundsMax = mesh->GetLocalBounds().Max,
				.bMirrored = volumeScale < 0.0f});
	}
}

void RenderSceneFrameBuilder::Build(RenderScene& scene, RenderSceneFrame& frame)
{
	frame.MaterialTable = scene.UpdateMaterialTable();
	frame.Sky = ResolveSky(scene, m_textures);
	GatherMeshInstances(scene, m_meshes, *frame.MaterialTable, frame.MeshInstances);
	AssignJointMatrixRanges(scene, frame, m_jointMatrixCopies);
	CopyJointMatrices(m_tasks, m_jointMatrixCopies, frame);

	const auto& lights = scene.GetLights();
	GatherLights(lights, frame);
	scene.RecordRenderedTransforms(frame);
}
