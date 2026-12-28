// Brings the scene's acceleration structure up to date before any pass traces rays against it.

#pragma once

#include "FrameGraph/FrameGraph.h"
#include "Passes/RenderFrame.h"

class RayTracingScene;

void AddRayTracingScenePass(FrameGraph& graph, const RenderFrame& frame, RayTracingScene& rayTracingScene);

inline FrameGraphAccelerationStructureHandle RegisterSceneTlas(FrameGraph& graph, const RenderFrame& frame)
{
	const auto tlas = graph.RegisterExternalAccelerationStructure("SceneTlas", frame.SceneTlas);
	return tlas;
}

// The build and every shader tracing this scene must refer to the same acceleration structure.
template <typename TParameters> void BindRayTracingScene(FrameGraph& graph, TParameters& parameters, const RenderFrame& frame)
{
	const auto& buffers = frame.Scene.GpuBuffers;
	const auto& hits = buffers.RayTracing;
	parameters.SceneTlas = RegisterSceneTlas(graph, frame);
	parameters.RayTracingHitVertices = graph.RegisterExternalBuffer(hits.Vertices, "RayTracingHitVertices");
	parameters.RayTracingHitIndices = graph.RegisterExternalBuffer(hits.Indices, "RayTracingHitIndices");
	parameters.RayTracingHitInstances = graph.RegisterExternalBuffer(hits.Instances, "RayTracingHitInstances");
	parameters.SkinInfluences = graph.RegisterExternalBuffer(hits.SkinInfluences, "RayTracingHitSkinInfluences");
	parameters.MeshInstances = graph.RegisterExternalBuffer(buffers.Geometry.MeshInstances, "MeshInstances");
	parameters.JointMatrices = graph.RegisterExternalBuffer(buffers.Geometry.JointMatrices, "JointMatrices");
	parameters.SceneMaterials = graph.RegisterExternalBuffer(buffers.Materials, "SceneMaterials");
	parameters.MaterialTextureTable = frame.Scene.MaterialTable->GetTextureTable();
}
