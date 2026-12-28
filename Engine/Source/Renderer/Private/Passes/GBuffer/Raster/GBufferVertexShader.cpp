// Registers the vertex shader of scene meshes and fills its per-view inputs.

#include "Passes/GBuffer/Raster/GBufferVertexShader.h"

#include "FrameGraph/FrameGraph.h"

IMPLEMENT_GLOBAL_SHADER(GBufferVS, "/Engine/Passes/GBuffer/Raster/GBufferVS.hlsl", "main", Vertex);

void BindGBufferVertexParameters(FrameGraph& graph, GBufferVS::Parameters& parameters, const RenderFrame& frame)
{
	const auto& geometry = frame.Scene.GpuBuffers.Geometry;
	parameters.MeshInstances = graph.RegisterExternalBuffer(geometry.MeshInstances, "MeshInstances");
	parameters.MeshInstanceSlots = graph.RegisterExternalBuffer(geometry.MeshInstanceSlots, "MeshInstanceSlots");
	parameters.JointMatrices = graph.RegisterExternalBuffer(geometry.JointMatrices, "JointMatrices");
	parameters.PreviousJointMatrices = graph.RegisterExternalBuffer(geometry.PreviousJointMatrices, "PreviousJointMatrices");
	parameters.ViewCamera = frame.View.CameraUniform;
	parameters.ViewTemporal = frame.View.TemporalUniform;
}
