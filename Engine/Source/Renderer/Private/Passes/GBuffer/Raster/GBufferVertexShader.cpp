// Registers the vertex shader of scene meshes and fills its per-view inputs.

#include "Passes/GBuffer/Raster/GBufferVertexShader.h"

#include "Scene/GpuScene/GpuSceneFrameGraphBuffers.h"

IMPLEMENT_GLOBAL_SHADER(GBufferVS, "/Engine/Passes/GBuffer/Raster/GBufferVS.hlsl", "main", Vertex);

void BindGBufferVertexParameters(GBufferVS::Parameters& parameters, const RenderFrame& frame, const GpuSceneFrameGraphBuffers& scene)
{
	parameters.MeshInstances = scene.Geometry.MeshInstances;
	parameters.MeshInstanceSlots = scene.Geometry.MeshInstanceSlots;
	parameters.JointMatrices = scene.Geometry.JointMatrices;
	parameters.PreviousJointMatrices = scene.Geometry.PreviousJointMatrices;
	parameters.ViewCamera = frame.View.CameraUniform;
	parameters.ViewTemporal = frame.View.TemporalUniform;
}
