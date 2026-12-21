#pragma once

#include "Frame/Graph/RenderFrameGraphResources.h"
#include "Frame/RenderFrame.h"
#include "RHI/Public/Samplers/RhiSamplerDesc.h"
#include "Scene/GpuScene/RenderSceneGpuBindings.h"
#include "Scene/Preparation/PreparedRenderScene.h"
#include "Scene/Materials/MaterialEmissionControls.h"
#include "ShaderData/FrameUniformData.h"
#include "ShaderData/SkyUniformData.h"
#include "View/RenderView.h"

template <typename TParameterInstance> void BindSceneShaderParameters(const RenderFrame& frame, TParameterInstance& parameters, const RenderFrameGraphResources& resources)
{
	const RenderSceneGpuResources& scene = resources.ImportedScene.Scene;

	if constexpr (requires { parameters->EmissiveEnabled; })
	{
		parameters->EmissiveEnabled = CVarEmissiveEnabled.Get() ? 1u : 0u;
	}

	if constexpr (requires { parameters->SceneTlas; })
	{
		parameters->SceneTlas = resources.SceneTlas;
	}
	if constexpr (requires { parameters->SkyTexture; })
	{
		parameters->SkyTexture = resources.ImportedScene.Sky;
	}
	if constexpr (requires { parameters->DirectionalLights; })
	{
		parameters->DirectionalLights = scene.Lighting.DirectionalLights;
	}
	if constexpr (requires { parameters->PointLights; })
	{
		parameters->PointLights = scene.Lighting.PointLights;
	}
	if constexpr (requires { parameters->SpotLights; })
	{
		parameters->SpotLights = scene.Lighting.SpotLights;
	}
	if constexpr (requires { parameters->RectLights; })
	{
		parameters->RectLights = scene.Lighting.RectLights;
	}
	if constexpr (requires { parameters->RayTracingHitVertices; })
	{
		parameters->RayTracingHitVertices = scene.RayTracing.Vertices;
	}
	if constexpr (requires { parameters->SkinInfluences; })
	{
		parameters->SkinInfluences = scene.RayTracing.SkinInfluences;
	}
	if constexpr (requires { parameters->RayTracingHitIndices; })
	{
		parameters->RayTracingHitIndices = scene.RayTracing.Indices;
	}
	if constexpr (requires { parameters->RayTracingHitInstances; })
	{
		parameters->RayTracingHitInstances = scene.RayTracing.Instances;
	}
	if constexpr (requires { parameters->SceneMaterials; })
	{
		parameters->SceneMaterials = scene.Materials;
	}
	if constexpr (requires { parameters->MeshInstances; })
	{
		parameters->MeshInstances = scene.Geometry.MeshInstances;
	}
	if constexpr (requires { parameters->JointMatrices; })
	{
		parameters->JointMatrices = scene.Geometry.JointMatrices;
	}
	if constexpr (requires { parameters->PreviousJointMatrices; })
	{
		parameters->PreviousJointMatrices = scene.Geometry.PreviousJointMatrices;
	}
	if constexpr (requires { parameters->SamplerLinearNoMipWrapClampClamp; })
	{
		parameters->SamplerLinearNoMipWrapClampClamp = RhiSamplerDesc{
			.MinMagFilter = RhiSamplerMinMagFilter::Linear,
			.MipFilter = RhiSamplerMipFilter::None,
			.Address = RhiSamplerAddressModes{.U = RhiSamplerAddressMode::Wrap, .V = RhiSamplerAddressMode::Clamp, .W = RhiSamplerAddressMode::Clamp}
		};
	}

	if constexpr (requires { parameters->Frame; })
	{
		parameters->Frame = BuildFrameUniformData(frame.Identity.FrameId, frame.UnscaledDelta);
	}
	if constexpr (requires { parameters->View; } || requires { parameters->ViewCamera; } || requires { parameters->ViewTemporal; })
	{
		if constexpr (requires { parameters->View; })
		{
			parameters->View = frame.View.uniform;
		}
		if constexpr (requires { parameters->ViewCamera; })
		{
			parameters->ViewCamera = frame.View.cameraUniform;
		}
		if constexpr (requires { parameters->ViewTemporal; })
		{
			parameters->ViewTemporal = frame.View.temporalUniform;
		}
	}
	if constexpr (requires { parameters->Sky; } || requires { parameters->SceneLighting; } || requires { parameters->MaterialTextureTable; })
	{
		if constexpr (requires { parameters->Sky; })
		{
			parameters->Sky = MakeSkyUniformData(frame.PreparedScene.sky);
		}
		if constexpr (requires { parameters->SceneLighting; })
		{
			parameters->SceneLighting = frame.PreparedScene.gpuBindings->Lighting.Uniform;
		}
		if constexpr (requires { parameters->MaterialTextureTable; })
		{
			parameters->MaterialTextureTable = frame.PreparedScene.materialTextureTable.Binding;
		}
	}
}
