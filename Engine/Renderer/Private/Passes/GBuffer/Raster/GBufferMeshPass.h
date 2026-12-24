#pragma once

#include "Passes/GBuffer/Raster/GBufferShaders.h"
#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"

#include <cstdint>
#include <functional>
#include <vector>

class GpuMesh;
class GpuMeshCache;
class RenderBindingLayout;
class RenderCommandList;
class RenderPassRuntimeCache;
class RenderPipeline;
class ShaderParameterMetadata;
struct GraphicsPipelineDesc;
struct MaterialData;
struct MeshInstanceBatch;
struct PassCommandContext;
struct PreparedRenderScene;
struct RenderView;

struct GBufferShaderParameters final
{
	GBufferVS::Parameters Vertex;
	GBufferPS::Parameters Pixel;

	static const ShaderParameterMetadata& GetMetadata();
};

class GBufferMeshPass final
{
public:
	GBufferMeshPass(GpuMeshCache& gpuMeshCache, const PreparedRenderScene& scene, const RenderView& view) noexcept;
	GBufferMeshPass(const GBufferMeshPass&) = delete;
	GBufferMeshPass(GBufferMeshPass&&) noexcept = default;

	void MaterializePipelines(const RenderPassRuntimeCache& runtimeCache, const GraphicsPipelineDesc& passState);
	void PrepareRasterPass(RenderCommandList& commandList) const;
	void Draw(PassCommandContext& context, const GBufferShaderParameters& passParameters);

private:
	struct PreparedDraw final
	{
		std::reference_wrapper<const GpuMesh> Mesh;
		std::uint32_t FirstInstance;
		std::uint32_t InstanceCount;
		std::uint32_t MaterialSlot;
		RhiDescriptorTableHandle MaterialTextures;
		std::reference_wrapper<const RenderBindingLayout> BindingLayout;
		std::reference_wrapper<const RenderPipeline> Pipeline;
	};

	const GpuMesh* ResolveDrawableMesh(const MeshInstanceBatch& batch) const noexcept;

	const GpuMeshCache& m_gpuMeshCache;
	const PreparedRenderScene& m_scene;
	const RenderView& m_view;
	std::vector<PreparedDraw> m_preparedDraws;
};
