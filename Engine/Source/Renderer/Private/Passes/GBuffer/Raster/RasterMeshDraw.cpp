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
	auto& material = m_frame.Scene.MaterialTable->GetMaterials()[batch.MaterialSlot];
	return material;
}

const GpuMesh* RasterMeshDrawPreparation::ResolveDrawableMesh(const MeshInstanceBatch& batch) const noexcept
{
	const std::size_t slotCount = m_frame.View.MeshBatches.RasterInstanceSlots.size();
	const bool bValidStart = batch.InstanceCount != 0 && batch.FirstInstance < slotCount;
	const bool bInvalidBatch = !bValidStart || batch.InstanceCount > slotCount - batch.FirstInstance;
	if (bInvalidBatch)
	{
		return nullptr;
	}

	const bool bMissingBindings = !GetMaterial(batch).RasterTextureTable || !batch.bSkinningReady;
	if (bMissingBindings)
	{
		return nullptr;
	}

	auto drawableMesh = m_gpuMeshCache.Resolve(batch.Mesh);
	return drawableMesh;
}

void RasterMeshDrawPreparation::AppendDraw(const MeshInstanceBatch& batch, RhiCullMode cullMode, std::vector<RasterMeshDraw>& draws) const
{
	const GpuMesh* mesh = ResolveDrawableMesh(batch);
	const bool bMissingMesh = mesh == nullptr;
	if (bMissingMesh)
	{
		return;
	}

	const bool bWireframe = m_frame.View.ViewMode == RenderViewMode::Wireframe;
	RhiGraphicsPipelineDesc drawState = m_passState;
	drawState.PrimitiveTopology = GpuMesh::PrimitiveTopology;
	drawState.VertexInput = mesh->GetVertexInputDeclaration();
	drawState.Rasterizer = {
		.FillMode = bWireframe ? RhiFillMode::Wireframe : RhiFillMode::Solid,
		.CullMode = bWireframe ? RhiCullMode::None : cullMode,
		.FrontFaceWinding = batch.bMirrored ? RhiFrontFaceWinding::CounterClockwise : GpuMesh::FrontFaceWinding};

	const auto& registration = GlobalShader<GBufferVS>::GetRegistration();
	const PipelineState pipeline = m_pipelineStateCache.GetOrCreateGraphicsPipeline(registration, m_pixelShader, drawState);

	draws.push_back(
		RasterMeshDraw{
			.Mesh = *mesh,
			.FirstInstance = batch.FirstInstance,
			.InstanceCount = batch.InstanceCount,
			.MaterialSlot = batch.MaterialSlot,
			.MaterialTextures = GetMaterial(batch).RasterTextureTable,
			.BindingLayout = pipeline.BindingLayout,
			.Pipeline = pipeline.Pipeline});
}

void BeginRasterMeshPass(PassCommandContext& context, const RenderView& view, const FrameGraphRenderTargetBindings& attachments)
{
	RhiCommandList& commandList = context.CommandList;
	commandList.SetViewport(view.Viewport);
	commandList.SetScissorRect(view.ScissorRect);
	context.Resources.BeginRasterPass(commandList, attachments);
	context.Resources.BindGlobalDescriptorState(commandList);
}

void SetVertexDrawParameters(GBufferVS::Parameters& parameters, const RasterMeshDraw& draw)
{
	const GpuMesh& mesh = draw.Mesh;
	parameters.FirstInstance = draw.FirstInstance;
	parameters.RasterSkinInfluences = mesh.GetSkinInfluencesShaderResourceView();
}

void RecordRasterMeshDraw(PassCommandContext& context, const RasterMeshDraw& draw, std::span<const ShaderParameterView> parameters)
{
	RhiCommandList& commandList = context.CommandList;
	const GpuMesh& mesh = draw.Mesh;
	mesh.Bind(commandList);
	commandList.SetPipeline(draw.Pipeline);
	BindShaderParameters(commandList, context.Resources, draw.BindingLayout, parameters, RhiBindPoint::Graphics);

	const auto indexCount = mesh.GetIndexCount();
	commandList.DrawIndexedInstanced(indexCount, draw.InstanceCount, 0u, 0, 0u);
}
