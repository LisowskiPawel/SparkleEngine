// Turns the mesh batches a view sees into draws of one raster pass, and records them.

#include "Passes/GBuffer/Raster/RasterMeshDraw.h"

#include "FrameGraph/Pipeline/PipelineStateCache.h"
#include "Meshes/GpuMeshCache.h"

RasterMeshDrawPreparation::RasterMeshDrawPreparation(
	const RenderFrame& frame,
	const GpuMeshCache& gpuMeshCache,
	PipelineStateCache& pipelineStateCache,
	const ShaderRegistrationDesc& pixelShader,
	const RhiGraphicsPipelineDesc& passState) noexcept :
	m_frame(frame),
	m_gpuMeshCache(gpuMeshCache),
	m_pipelineStateCache(pipelineStateCache),
	m_pixelShader(pixelShader),
	m_passState(passState)
{
}

const RenderMaterial& RasterMeshDrawPreparation::GetMaterial(const MeshInstanceBatch& batch) const noexcept
{
	return m_frame.Scene.MaterialTable->GetMaterials()[batch.materialSlot];
}

const GpuMesh* RasterMeshDrawPreparation::ResolveDrawableMesh(const MeshInstanceBatch& batch) const noexcept
{
	const std::size_t slotCount = m_frame.View.meshBatches.RasterInstanceSlots.size();
	const bool bValidStart = batch.instanceCount != 0 && batch.firstInstance < slotCount;
	if (!bValidStart || batch.instanceCount > slotCount - batch.firstInstance)
	{
		return nullptr;
	}
	if (!GetMaterial(batch).rasterTextureTable || !batch.bSkinningReady)
	{
		return nullptr;
	}
	return m_gpuMeshCache.Resolve(batch.Mesh);
}

void RasterMeshDrawPreparation::AppendDraw(const MeshInstanceBatch& batch, RhiCullMode cullMode, std::vector<RasterMeshDraw>& draws) const
{
	const GpuMesh* mesh = ResolveDrawableMesh(batch);
	if (mesh == nullptr)
	{
		return;
	}

	const bool bWireframe = m_frame.View.viewMode == RenderViewMode::Wireframe;
	RhiGraphicsPipelineDesc drawState = m_passState;
	drawState.PrimitiveTopology = GpuMesh::PrimitiveTopology;
	drawState.VertexInput = mesh->GetVertexInputDeclaration();
	drawState.Rasterizer = {
		.FillMode = bWireframe ? RhiFillMode::Wireframe : RhiFillMode::Solid,
		.CullMode = bWireframe ? RhiCullMode::None : cullMode,
		.FrontFaceWinding = batch.bMirrored ? RhiFrontFaceWinding::CounterClockwise : GpuMesh::FrontFaceWinding};
	const PipelineState pipeline = m_pipelineStateCache.GetOrCreateGraphicsPipeline(GlobalShader<GBufferVS>::GetRegistration(), m_pixelShader, drawState);

	draws.push_back(
		RasterMeshDraw{
			.Mesh = *mesh,
			.FirstInstance = batch.firstInstance,
			.InstanceCount = batch.instanceCount,
			.MaterialSlot = batch.materialSlot,
			.MaterialTextures = GetMaterial(batch).rasterTextureTable,
			.BindingLayout = pipeline.BindingLayout,
			.Pipeline = pipeline.Pipeline});
}

void BeginRasterMeshPass(PassCommandContext& context, const RenderView& view, const FrameGraphRenderTargetBindings& attachments)
{
	RhiCommandList& commandList = context.CommandList;
	commandList.SetViewport(view.viewport);
	commandList.SetScissorRect(view.scissorRect);
	context.Resources.BeginRasterPass(commandList, attachments);
	context.Resources.BindGlobalDescriptorState(commandList);
}

void SetVertexDrawParameters(GBufferVS::Parameters& parameters, const RasterMeshDraw& draw)
{
	const GpuMesh& mesh = draw.Mesh;
	parameters.FirstInstance = draw.FirstInstance;
	parameters.SkinInfluences = mesh.GetSkinInfluencesShaderResourceView();
}

void RecordRasterMeshDraw(PassCommandContext& context, const RasterMeshDraw& draw, std::span<const ShaderParameterView> parameters)
{
	RhiCommandList& commandList = context.CommandList;
	const GpuMesh& mesh = draw.Mesh;
	mesh.Bind(commandList);
	commandList.SetPipeline(draw.Pipeline);
	BindShaderParameters(commandList, context.Resources, draw.BindingLayout, parameters, RhiBindPoint::Graphics);
	commandList.DrawIndexedInstanced(mesh.GetIndexCount(), draw.InstanceCount, 0u, 0, 0u);
}
