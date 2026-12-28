// Turns the mesh batches a view sees into draws of one raster pass, and records them.

#pragma once

#include "FrameGraph/Execution/FrameGraphPassResources.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "FrameGraph/ShaderParameters/ShaderParameterBinding.h"
#include "Meshes/GpuMesh.h"
#include "Passes/GBuffer/Raster/GBufferVertexShader.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Pipeline/RhiPipelineDesc.h"

#include <functional>
#include <span>
#include <vector>

class GpuMeshCache;
class PipelineStateCache;
struct MeshInstanceBatch;
struct RenderMaterial;
struct ShaderRegistrationDesc;

// One mesh batch with the pipeline that draws it.
struct RasterMeshDraw final
{
	std::reference_wrapper<const GpuMesh> Mesh;
	std::uint32_t FirstInstance;
	std::uint32_t InstanceCount;
	std::uint32_t MaterialSlot;
	RhiDescriptorTableHandle MaterialTextures;
	std::reference_wrapper<const RhiBindingLayout> BindingLayout;
	std::reference_wrapper<const RhiPipeline> Pipeline;
};

// Pipelines are resolved while the pass is added; the recorded draws then only bind them.
class RasterMeshDrawPreparation final
{
public:
	RasterMeshDrawPreparation(
		const RenderFrame& frame,
		const GpuMeshCache& gpuMeshCache,
		PipelineStateCache& pipelineStateCache,
		const ShaderRegistrationDesc& pixelShader,
		const RhiGraphicsPipelineDesc& passState) noexcept;

	const RenderMaterial& GetMaterial(const MeshInstanceBatch& batch) const noexcept;

	// Adds nothing while the mesh, the textures or the joints of the batch are not ready. The wireframe view culls no faces.
	void AppendDraw(const MeshInstanceBatch& batch, RhiCullMode cullMode, std::vector<RasterMeshDraw>& draws) const;

private:
	const GpuMesh* ResolveDrawableMesh(const MeshInstanceBatch& batch) const noexcept;

	const RenderFrame& m_frame;
	const GpuMeshCache& m_gpuMeshCache;
	PipelineStateCache& m_pipelineStateCache;
	const ShaderRegistrationDesc& m_pixelShader;
	const RhiGraphicsPipelineDesc& m_passState;
};

void BeginRasterMeshPass(PassCommandContext& context, const RenderView& view, const FrameGraphRenderTargetBindings& attachments);

// The inputs that differ between draws. The pixel shaders of the passes name theirs in structs of their own.
void SetVertexDrawParameters(GBufferVS::Parameters& parameters, const RasterMeshDraw& draw);

void RecordRasterMeshDraw(PassCommandContext& context, const RasterMeshDraw& draw, std::span<const ShaderParameterView> parameters);
