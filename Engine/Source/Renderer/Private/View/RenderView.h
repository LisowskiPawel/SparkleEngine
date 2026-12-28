// One view of the scene as a frame renders it: its camera, the area it draws into and the mesh instances it shows.

#pragma once

#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"
#include "ShaderData/ViewCameraUniformData.h"
#include "ShaderData/ViewTemporalUniformData.h"
#include "ShaderData/ViewUniformData.h"
#include "View/MeshInstanceBatch.h"

struct RenderViewCameraData;

struct RenderView final
{
	RenderViewMode ViewMode = RenderViewMode::Lit;
	RenderViewportExtent RenderExtent = {};
	RenderViewportExtent OutputExtent = {};
	ViewportExposureOverrides ExposureOverrides;
	RhiViewport Viewport = {};
	RhiRect ScissorRect = {};
	ViewUniformData Uniform = {};
	ViewCameraUniformData CameraUniform = {};
	ViewTemporalUniformData TemporalUniform = {};
	MeshInstanceBatchList MeshBatches;
};

// Fills the camera and the area the view covers. What relates it to the previous frame and what it shows is added by others.
void BuildRenderView(RenderView& view, const RenderViewCameraData& camera, const ViewportRenderRequest& request, RenderViewportExtent outputExtent);
