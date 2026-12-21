#include "Scene/GpuScene/RenderSceneGpuBindings.h"

#include "Passes/GBuffer/Raster/GBufferMeshPass.h"
#include "FrameGraph/Execution/PassCommandContext.h"

#include "Commands/RenderCommandContext.h"
#include "Meshes/GpuMesh.h"
#include "Meshes/GpuMeshCache.h"
#include "Passes/Core/ShaderPass.h"
#include "RHI/Public/Bindings/RenderBindingLayout.h"
#include "Pipeline/PassPipelineRuntime.h"
#include "Pipeline/GraphicsPipelineMaterialization.h"
#include "Pipeline/RenderPassRuntimeCache.h"
#include "Passes/GBuffer/Raster/GBufferShaders.h"
#include "Scene/Materials/MaterialData.h"
#include "Scene/Preparation/PreparedRenderScene.h"
#include "View/RenderView.h"

void GBufferShaderParameters::Describe(ShaderParameterStructBuilder<GBufferShaderParameters>& builder)
{
	builder.Include(&GBufferShaderParameters::Vertex, ShaderStageVisibility::Vertex);
	builder.Include(&GBufferShaderParameters::Pixel, ShaderStageVisibility::Pixel);
}

void GBufferGraphParameters::Describe(ShaderParameterStructBuilder<GBufferGraphParameters>& builder)
{
	builder.RenderTarget("BaseColor", &GBufferGraphParameters::BaseColor, ShaderStageVisibility::AllGraphics);
	builder.RenderTarget("WorldNormal", &GBufferGraphParameters::WorldNormal, ShaderStageVisibility::AllGraphics);
	builder.RenderTarget("WorldTangent", &GBufferGraphParameters::WorldTangent, ShaderStageVisibility::AllGraphics);
	builder.RenderTarget("Material", &GBufferGraphParameters::Material, ShaderStageVisibility::AllGraphics);
	builder.RenderTarget("Emissive", &GBufferGraphParameters::Emissive, ShaderStageVisibility::AllGraphics);
	builder.RenderTarget("Subsurface", &GBufferGraphParameters::Subsurface, ShaderStageVisibility::AllGraphics);
	builder.RenderTarget("MotionVector", &GBufferGraphParameters::MotionVector, ShaderStageVisibility::AllGraphics);
	builder.RenderTarget("InstanceIdentity", &GBufferGraphParameters::InstanceIdentity, ShaderStageVisibility::AllGraphics);
	builder.DepthTarget("DeviceZ", &GBufferGraphParameters::DeviceZ, ShaderStageVisibility::AllGraphics);
	builder.Include(&GBufferGraphParameters::Shader);
}

GBufferMeshPass::GBufferMeshPass(GpuMeshCache& gpuMeshCache, const PreparedRenderScene& scene, const RenderView& view) noexcept :
	m_gpuMeshCache(gpuMeshCache),
	m_scene(scene),
	m_view(view)
{
}

const GBufferMeshPass::DrawParameterMetadata& GBufferMeshPass::GetDrawParameterMetadata() noexcept
{
	static const DrawParameterMetadata metadata = ShaderParameterStructBuilder<DrawParameters>::BuildMetadata("GBuffer.Draw");
	return metadata;
}

void GBufferMeshPass::PrepareRasterPass(RenderCommandList& commandList) const
{
	commandList.SetViewport(m_view.viewport);
	commandList.SetScissorRect(m_view.scissorRect);
}

void GBufferMeshPass::BindMaterial(DrawParameterInstance& drawParameters, const PreparedDraw& draw)
{
	drawParameters->Pixel.MaterialSlot = draw.MaterialSlot;
	const RhiDescriptorTableHandle textureTable = draw.MaterialTextures;
	drawParameters->Pixel.TextureBaseColor = {textureTable, MaterialTextureSlots::BaseColor};
	drawParameters->Pixel.TextureNormal = {textureTable, MaterialTextureSlots::Normal};
	drawParameters->Pixel.TextureRoughness = {textureTable, MaterialTextureSlots::Roughness};
	drawParameters->Pixel.TextureMetallic = {textureTable, MaterialTextureSlots::Metallic};
	drawParameters->Pixel.TextureOcclusion = {textureTable, MaterialTextureSlots::Occlusion};
	drawParameters->Pixel.TextureEmissive = {textureTable, MaterialTextureSlots::Emissive};
	drawParameters->Pixel.TextureSubsurfaceColor = {textureTable, MaterialTextureSlots::SubsurfaceColor};
	drawParameters->Pixel.TextureSubsurfaceStrength = {textureTable, MaterialTextureSlots::SubsurfaceStrength};
}

void GBufferMeshPass::ConfigureDrawParameters(const Parameters& passParameters, std::uint32_t firstInstance, DrawParameterInstance& drawParameters)
{
	drawParameters->Vertex = passParameters.Shader.Vertex;
	drawParameters->Pixel = passParameters.Shader.Pixel;
	drawParameters->Vertex.FirstInstance = firstInstance;
}

RhiRasterizerState GBufferMeshPass::ResolveRasterizerState(const MaterialData& material, const GpuMesh& gpuMesh, bool bWireframe) noexcept
{
	return RhiRasterizerState{
		.FillMode = bWireframe ? RhiFillMode::Wireframe : RhiFillMode::Solid,
		.CullMode = material.bDoubleSided || bWireframe ? ERhiCullMode::None : ERhiCullMode::Back,
		.FrontFaceWinding = gpuMesh.GetFrontFaceWinding(),
		.bDepthClipEnable = gpuMesh.UsesDepthClipping()
	};
}

void GBufferMeshPass::DrawBatch(
	const FrameGraphResourceCommands& resources,
	RenderCommandContext& commandContext,
	const Parameters& passParameters,
	const DrawParameterMetadata& drawParameterMetadata,
	const PreparedDraw& draw)
{
	const GpuMesh& mesh = draw.Mesh.get();
	RenderCommandList& commandList = commandContext.GetRenderCommandList();
	mesh.Bind(commandList);

	DrawParameterInstance drawParameters(drawParameterMetadata);
	ConfigureDrawParameters(passParameters, draw.FirstInstance, drawParameters);
	drawParameters->Vertex.SkinInfluences = mesh.GetSkinInfluencesShaderResourceView();
	BindMaterial(drawParameters, draw);

	BindRasterShaderPass(commandList, resources, draw.BindingLayout.get(), draw.Pipeline.get(), drawParameters.GetPassParameterSet());

	commandContext.DrawIndexedInstanced(mesh.GetIndexCount(), draw.InstanceCount, 0, 0, 0);
}

void GBufferMeshPass::Draw(PassCommandContext& context, ParameterInstance& parameters)
{
	const Parameters& passParameters = parameters.GetFields();
	const DrawParameterMetadata& drawParameterMetadata = GetDrawParameterMetadata();
	for (const PreparedDraw& draw : m_preparedDraws)
	{
		DrawBatch(context.Resources, context.Commands, passParameters, drawParameterMetadata, draw);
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

GBufferMeshPass::PreparedDraw GBufferMeshPass::PrepareBatchDraw(
	const MeshInstanceBatch& batch,
	const GpuMesh& mesh,
	const RenderPassRuntimeCache& runtimeCache,
	const RasterPassRenderState& renderState,
	const GraphicsAttachmentSignature& attachments) const
{
	const MaterialData& material = m_scene.materials[batch.materialSlot];
	const bool bWireframe = m_view.viewMode == RenderViewMode::Wireframe;
	const auto rasterizerState = ResolveRasterizerState(material, mesh, bWireframe);

	const GraphicsPipelineRequest pipelineRequest = BuildGraphicsPipelineRequest(renderState, rasterizerState, mesh.GetPrimitiveTopology(), mesh.GetVertexInputDeclaration(), attachments);

	const RasterPassRuntime pipeline = runtimeCache.MaterializeGraphicsShaderRuntime(GlobalShader<GBufferVS>::GetRegistration(), GlobalShader<GBufferPS>::GetRegistration(), pipelineRequest);

	return PreparedDraw{
		.Mesh = std::cref(mesh),
		.FirstInstance = batch.firstInstance,
		.InstanceCount = batch.instanceCount,
		.MaterialSlot = batch.materialSlot,
		.MaterialTextures = material.rasterTextureTable.Table,
		.BindingLayout = std::ref(pipeline.BindingLayout),
		.Pipeline = std::ref(pipeline.Pipeline)
	};
}

void GBufferMeshPass::MaterializePipelines(const RenderPassRuntimeCache& runtimeCache, const RasterPassRenderState& renderState, const GraphicsAttachmentSignature& attachments)
{
	m_preparedDraws.clear();
	if (m_scene.gpuBindings == nullptr || !m_scene.gpuBindings->Geometry.HasMeshInstanceBuffers())
	{
		return;
	}

	for (const MeshInstanceBatch& batch : m_view.meshBatches.Batches)
	{
		if (const GpuMesh* mesh = ResolveDrawableMesh(batch))
		{
			m_preparedDraws.push_back(PrepareBatchDraw(batch, *mesh, runtimeCache, renderState, attachments));
		}
	}
}
