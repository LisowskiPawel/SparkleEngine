// Derives the scene one frame renders from the render thread's scene.

#include "Scene/Frame/RenderSceneFrameBuilder.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Meshes/GpuMesh.h"
#include "Meshes/GpuMeshCache.h"
#include "Scene/Frame/RenderSceneFrame.h"
#include "Scene/Frame/RenderSceneFrameLights.h"
#include "Scene/LightRenderingSettings.h"
#include "Scene/MeshRenderingSettings.h"
#include "Scene/RenderScene.h"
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
	const GpuTexture* texture = textures.ResolveTextureOrDefault(image.texturePath, DefaultTexture::Sky);
	if (texture == nullptr || !*texture)
	{
		Diagnostics::Fatal(g_renderSceneFrameBuilderLogger, __FILE__, __LINE__, "Scene sky texture is unavailable.");
	}
	return {.Texture = texture, .Luminance = image.luminance, .RotationRadians = image.rotationRadians};
}

static RenderSky ResolveSky(const RenderScene& scene, const TextureCache& textures)
{
	static const SceneSkyDesc defaultSky;
	const SceneSkyDesc& sky = scene.GetDrawnSky() ? *scene.GetDrawnSky() : defaultSky;
	const RenderSkyImage image = ResolveSkyImage(sky.image, textures);
	const RenderSkyImage secondImage = ResolveSkyImage(sky.secondImage, textures);
	const bool bDrawable = sky.bEnabled && !scene.IsFirstSkyLoading();
	return {
		.Image = image,
		.SecondImage = secondImage,
		.Color = sky.color,
		.RotationRadians = sky.rotationRadians,
		.PreviousRotationRadians = scene.GetRenderedSkyRotation().value_or(sky.rotationRadians),
		.bEnabled = bDrawable && IsSkyRenderingEnabled()};
}

static std::uint32_t ResolveMaterialSlot(MaterialHandle material, const RenderMaterialTable& materials)
{
	const bool bCurrentHandle = material.IsValid() && material.GetGeneration() == materials.Generation;
	if (!bCurrentHandle || material.GetIndex() >= materials.Values.size())
	{
		Diagnostics::Fatal(g_renderSceneFrameBuilderLogger, __FILE__, __LINE__, "Render object references an invalid material handle.");
	}
	return material.GetIndex();
}

static void GatherMeshInstances(const RenderScene& scene, const GpuMeshCache& meshes, const GpuMaterialTable& materialTable, std::vector<MeshInstance>& instances)
{
	const std::span<const RenderMaterial> materials = materialTable.GetMaterials();
	instances.clear();
	for (const RenderPrimitive& primitive : scene.GetPrimitives())
	{
		if (!primitive.Dynamic.bVisible || !IsMeshRenderingEnabled(primitive.Static.MeshKind))
		{
			continue;
		}

		// A mesh that is still being uploaded joins the frame once the GPU holds it.
		const GpuMesh* mesh = meshes.Resolve(primitive.GpuMesh);
		if (mesh == nullptr)
		{
			continue;
		}

		const std::uint32_t materialSlot = ResolveMaterialSlot(primitive.Static.Material, scene.GetMaterials());
		const DirectX::XMMATRIX localToWorld = DirectX::XMLoadFloat4x4(&primitive.Dynamic.WorldMatrix);
		const float volumeScale = DirectX::XMVectorGetX(DirectX::XMMatrixDeterminant(localToWorld));
		instances.push_back(
			{.Object = primitive.Object,
				.Mesh = primitive.GpuMesh,
				.MeshKind = primitive.Static.MeshKind,
				.MaterialSlot = materialSlot,
				.SkeletonAssetId = primitive.Static.SkeletonAssetId,
				.WorldMatrix = primitive.Dynamic.WorldMatrix,
				.PreviousWorldMatrix = primitive.RenderedWorldMatrix.value_or(primitive.Dynamic.WorldMatrix),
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
	GatherLights(scene.GetLights(), frame);
	scene.RecordRenderedTransforms(frame);
}
