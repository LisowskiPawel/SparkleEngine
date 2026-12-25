#include "Passes/GBuffer/Raster/GBufferMeshPass.h"

#include "FrameGraph/Execution/RenderCommandContext.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "Meshes/GpuMesh.h"
#include "Meshes/GpuMeshCache.h"
#include "FrameGraph/Pipeline/RenderPassRuntimeCache.h"
#include "RHI/Public/Pipeline/RhiPipelineDesc.h"
#include "Scene/GpuScene/RenderSceneGpuBindings.h"
#include "Scene/Materials/MaterialData.h"
#include "Scene/Preparation/PreparedRenderScene.h"
#include "FrameGraph/ShaderParameters/TypedPassParameterInstance.h"
#include "View/RenderView.h"

#include <cstddef>

const ShaderParameterMetadata& GBufferShaderParameters::GetMetadata()
{
	static const ShaderParameterMetadata metadata = []
	{
		ShaderParameterMetadata result("GBuffer");
		result.Include(GBufferVS::Parameters::GetShaderParameterStructDescriptor(), ShaderStageVisibility::Vertex, offsetof(GBufferShaderParameters, Vertex));
		result.Include(GBufferPS::Parameters::GetShaderParameterStructDescriptor(), ShaderStageVisibility::Pixel, offsetof(GBufferShaderParameters, Pixel));
		return result;
	}();
	return metadata;
}

GBufferMeshPass::GBufferMeshPass(GpuMeshCache& gpuMeshCache, const PreparedRenderScene& scene, const RenderView& view) noexcept :
	m_gpuMeshCache(gpuMeshCache),
	m_scene(scene),
	m_view(view)
{
}

void GBufferMeshPass::PrepareRasterPass(RhiCommandList& commandList) const
{
	commandList.SetViewport(m_view.viewport);
	commandList.SetScissorRect(m_view.scissorRect);
}

void GBufferMeshPass::Draw(PassCommandContext& context, const GBufferShaderParameters& passParameters)
{
	RhiCommandList& commandList = context.Commands.GetRhiCommandList();
	context.Resources.BindGlobalDescriptorState(commandList);

	TypedPassParameterInstance<GBufferShaderParameters> drawParameters(GBufferShaderParameters::GetMetadata());
	*drawParameters = passParameters;
	for (const PreparedDraw& draw : m_preparedDraws)
	{
		const GpuMesh& mesh = draw.Mesh;
		mesh.Bind(commandList);
		drawParameters->Vertex.FirstInstance = draw.FirstInstance;
		drawParameters->Vertex.SkinInfluences = mesh.GetSkinInfluencesShaderResourceView();
		drawParameters->Pixel.MaterialSlot = draw.MaterialSlot;
		drawParameters->Pixel.RasterMaterialTextures = draw.MaterialTextures;

		commandList.SetPipeline(draw.Pipeline);
		BindPassParameters(commandList, context.Resources, draw.BindingLayout, drawParameters.Commit(), ERhiBindPoint::Graphics);
		context.Commands.DrawIndexedInstanced(mesh.GetIndexCount(), draw.InstanceCount);
	}
	m_preparedDraws.clear();
}

const GpuMesh* GBufferMeshPass::ResolveDrawableMesh(const MeshInstanceBatch& batch) const noexcept
{
	const auto slotCount = m_view.meshBatches.RasterInstanceSlots.size();
	const bool bValidStart = batch.instanceCount != 0 && batch.firstInstance < slotCount;
	if (!bValidStart || batch.instanceCount > slotCount - batch.firstInstance)
	{
		return nullptr;
	}
	const GpuMesh* mesh = m_gpuMeshCache.Resolve(batch.Mesh);
	const bool bUsableMesh = mesh && mesh->IsValid();
	if (!bUsableMesh || batch.materialSlot >= m_scene.materials.size())
	{
		return nullptr;
	}

	const MaterialData& material = m_scene.materials[batch.materialSlot];
	if (!material.gpuHandle || !material.rasterTextureTable)
	{
		return nullptr;
	}
	if (batch.meshKind == SceneMeshKind::Skeletal)
	{
		const bool bHasSkinningBuffers = m_scene.gpuBindings->Geometry.HasSkinningBuffers();
		if (!bHasSkinningBuffers || !batch.bSkinningReady)
		{
			return nullptr;
		}
	}
	return mesh;
}

void GBufferMeshPass::MaterializePipelines(const RenderPassRuntimeCache& runtimeCache, const GraphicsPipelineDesc& passState)
{
	const bool bWireframe = m_view.viewMode == RenderViewMode::Wireframe;
	m_preparedDraws.clear();
	for (const MeshInstanceBatch& batch : m_view.meshBatches.Batches)
	{
		const GpuMesh* mesh = ResolveDrawableMesh(batch);
		if (mesh == nullptr)
		{
			continue;
		}

		const MaterialData& material = m_scene.materials[batch.materialSlot];
		GraphicsPipelineDesc drawState = passState;
		drawState.PrimitiveTopology = mesh->GetPrimitiveTopology();
		drawState.VertexInput = mesh->GetVertexInputDeclaration();
		drawState.Rasterizer = {
			.FillMode = bWireframe ? RhiFillMode::Wireframe : RhiFillMode::Solid,
			.CullMode = material.bDoubleSided || bWireframe ? ERhiCullMode::None : ERhiCullMode::Back,
			.FrontFaceWinding = mesh->GetFrontFaceWinding(),
			.bDepthClipEnable = mesh->UsesDepthClipping()
		};
		const PassPipelineRuntime runtime = runtimeCache.MaterializeGraphicsShaderRuntime(GlobalShader<GBufferVS>::GetRegistration(), GlobalShader<GBufferPS>::GetRegistration(), drawState);

		m_preparedDraws.push_back(
			PreparedDraw{
				.Mesh = *mesh,
				.FirstInstance = batch.firstInstance,
				.InstanceCount = batch.instanceCount,
				.MaterialSlot = batch.materialSlot,
				.MaterialTextures = material.rasterTextureTable,
				.BindingLayout = runtime.BindingLayout,
				.Pipeline = runtime.Pipeline
			});
	}
}
