// Resolves pipelines while building the graph and records the prepared mesh draws on the pass's command list.

#include "Passes/GBuffer/Raster/RasterMeshDraw.h"

#include "FrameGraph/Execution/FrameGraphPassResources.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "FrameGraph/FrameGraph.h"
#include "FrameGraph/Pipeline/PipelineStateCache.h"
#include "Meshes/GpuMeshCache.h"
#include "Passes/GBuffer/Raster/GBufferVertexShader.h"
#include "RHI/Public/Commands/RhiCommandList.h"

#include <span>
#include <utility>
#include <vector>

struct RasterMeshDraw final
{
	const GpuMesh& Mesh;
	const MeshInstanceBatch& Batch;
	RhiDescriptorTableHandle MaterialTextures;
	PipelineState State;
};

// Blended meshes draw the far faces first. Wireframe already draws both sides in a single draw.
static std::span<const RhiCullMode> GetCullModes(bool bWireframe, bool bDoubleSided, bool bBlended) noexcept
{
	static constexpr RhiCullMode bothSides[]{RhiCullMode::None};
	static constexpr RhiCullMode frontOnly[]{RhiCullMode::Back};
	static constexpr RhiCullMode backThenFront[]{RhiCullMode::Front, RhiCullMode::Back};

	const bool bDrawBothSides = bDoubleSided && !bBlended;
	if (bWireframe || bDrawBothSides)
	{
		return bothSides;
	}

	if (bDoubleSided)
	{
		return backThenFront;
	}

	return frontOnly;
}

static bool IsDrawable(const MeshInstanceBatch& batch, const RenderMaterial& material, std::size_t slotCount) noexcept
{
	const bool bValidStart = batch.InstanceCount != 0 && batch.FirstInstance < slotCount;
	const bool bValidRange = bValidStart && batch.InstanceCount <= slotCount - batch.FirstInstance;
	const bool bReady = material.RasterTextureTable && batch.bSkinningReady;
	return bValidRange && bReady;
}

static std::vector<RasterMeshDraw> PrepareRasterMeshDraws(
	const RenderFrame& frame,
	const GpuMeshCache& gpuMeshCache,
	PipelineStateCache& pipelines,
	const ShaderRegistrationDesc& pixelShader,
	RhiGraphicsPipelineDesc state)
{
	const auto& batches = frame.View.MeshBatches;
	const bool bBlended = state.Blend == RhiBlendMode::AddOverTransmitted;
	const auto& visible = bBlended ? batches.BlendedBatches : batches.Batches;
	const auto materials = frame.Scene.Geometry.MaterialTable->GetMaterials();
	const auto& vertexShader = GBufferVS::GetRegistration();
	const bool bWireframe = frame.View.ViewMode == RenderViewMode::Wireframe;
	state.Rasterizer.FillMode = bWireframe ? RhiFillMode::Wireframe : RhiFillMode::Solid;
	state.PrimitiveTopology = GpuMesh::PrimitiveTopology;

	std::vector<RasterMeshDraw> draws;
	draws.reserve(visible.size());
	for (const MeshInstanceBatch& batch : visible)
	{
		const RenderMaterial& material = materials[batch.MaterialSlot];
		if (!IsDrawable(batch, material, batches.RasterInstanceSlots.size()))
		{
			continue;
		}

		const GpuMesh* mesh = gpuMeshCache.Resolve(batch.Mesh);
		if (!mesh)
		{
			continue;
		}

		state.VertexInput = mesh->GetVertexInputDeclaration();
		state.Rasterizer.FrontFaceWinding = batch.bMirrored ? RhiFrontFaceWinding::CounterClockwise : GpuMesh::FrontFaceWinding;
		for (RhiCullMode cullMode : GetCullModes(bWireframe, material.bDoubleSided, bBlended))
		{
			state.Rasterizer.CullMode = cullMode;
			const PipelineState pipeline = pipelines.GetOrCreateGraphicsPipeline(vertexShader, pixelShader, state);
			draws.push_back({*mesh, batch, material.RasterTextureTable, pipeline});
		}
	}

	return draws;
}

static void DrawRasterMeshes(
	PassCommandContext& context,
	const RenderView& view,
	const FrameGraphRenderTargetBindings& attachments,
	std::span<const RasterMeshDraw> draws,
	GBufferVS::Parameters& vertex,
	RasterMaterialParameters& material,
	std::span<const ShaderParameterView> parameters)
{
	RhiCommandList& commands = context.CommandList;
	commands.SetViewport(view.Viewport);
	commands.SetScissorRect(view.ScissorRect);
	context.Resources.BeginRasterPass(commands, attachments);
	context.Resources.BindGlobalDescriptorState(commands);

	for (const RasterMeshDraw& draw : draws)
	{
		vertex.FirstInstance = draw.Batch.FirstInstance;
		vertex.RasterSkinInfluences = draw.Mesh.GetSkinInfluencesShaderResourceView();
		material.MaterialSlot = draw.Batch.MaterialSlot;
		material.RasterMaterialTextures = draw.MaterialTextures;

		draw.Mesh.Bind(commands);
		commands.SetPipeline(draw.State.Pipeline);
		BindShaderParameters(commands, context.Resources, draw.State.BindingLayout, parameters, RhiBindPoint::Graphics);

		const auto indexCount = draw.Mesh.GetIndexCount();
		commands.DrawIndexedInstanced(indexCount, draw.Batch.InstanceCount, 0u, 0, 0u);
	}

	commands.EndRasterPass();
}

void AddRasterMeshPass(
	FrameGraph& graph,
	const RenderFrame& frame,
	const GpuMeshCache& gpuMeshCache,
	const FrameGraphRenderTargetBindings& attachments,
	const RhiGraphicsPipelineDesc& pipeline,
	RasterMeshPixelShader pixel)
{
	auto* vertex = graph.AllocParameters<GBufferVS>();
	BindGBufferVertexParameters(graph, *vertex, frame);

	const RhiGraphicsPipelineDesc state = graph.ResolveRasterPipelineState(attachments, pipeline);
	PipelineStateCache& pipelines = graph.GetPipelineStateCache();
	auto draws = PrepareRasterMeshDraws(frame, gpuMeshCache, pipelines, pixel.Registration, state);

	const ShaderParameterView parameters[]{{GBufferVS::GetParameterStructDescriptor(), vertex}, pixel.Parameters};
	graph.AddRasterPass(
		pixel.Registration.ShaderName,
		attachments,
		parameters,
		[&view = frame.View, attachments, draws = std::move(draws), vertex, &material = pixel.Material, parameters](PassCommandContext& context)
		{ DrawRasterMeshes(context, view, attachments, draws, *vertex, material, parameters); });
}
