// Imports the scene for ray queries and records the acceleration structure build.

#pragma once

#include "FrameGraph/ShaderParameters/ShaderParameterMacros.h"
#include "Shaders/Material/MaterialTextureTableCapacity.hlsli"

class FrameGraph;
class RayTracingScene;
struct RenderSceneFrame;

// Every shader that traces material hits reads this same geometry and material table.
BEGIN_SHADER_PARAMETER_STRUCT(RayTracingSceneParameters, )
	SHADER_PARAMETER_ACCELERATION_STRUCTURE(SceneTlas)
	SHADER_PARAMETER_BUFFER_SRV(VertexData, RayTracingHitVertices)
	SHADER_PARAMETER_BUFFER_SRV(uint32_t, RayTracingHitIndices)
	SHADER_PARAMETER_BUFFER_SRV(RayTracingHitInstance, RayTracingHitInstances)
	SHADER_PARAMETER_BUFFER_SRV(VertexSkinInfluenceData, SkinInfluences)
	SHADER_PARAMETER_BUFFER_SRV(MeshInstanceData, MeshInstances)
	SHADER_PARAMETER_BUFFER_SRV(JointMatrixData, JointMatrices)
	SHADER_PARAMETER_BUFFER_SRV(MaterialShaderData, SceneMaterials)
	SHADER_PARAMETER_TEXTURE_SRV_ARRAY(Texture2D, MaterialTextureTable, MaterialTextureTableFixedCapacity)
END_SHADER_PARAMETER_STRUCT()

void BindRayTracingScene(FrameGraph& graph, RayTracingSceneParameters& parameters, const RenderSceneFrame& scene);
void AddRayTracingScenePass(FrameGraph& graph, const RenderSceneFrame& scene, RayTracingScene& rayTracingScene);
