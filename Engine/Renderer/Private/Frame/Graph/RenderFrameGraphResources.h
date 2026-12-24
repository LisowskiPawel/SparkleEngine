#pragma once

#include "Frame/Graph/RenderFrameGraphTargets.h"
#include "Resources/History/FrameHistory.h"
#include "Scene/GpuScene/RenderSceneFrameGraphResources.h"
#include "FrameGraph/FrameGraphResourceHandle.h"

class FrameGraph;
struct RenderFrameGraphSettings;

struct RenderFrameGraphTransientResources final
{
	SceneRenderTargets Scene = {};
	GBufferRenderTargets GBuffer = {};
	LightingRenderTargets Lighting = {};
	FrameGraphTextureHandle ShadowVisibilitySignal = {};
	FrameGraphTextureHandle Exposure = {};
};

struct RenderFrameGraphImportedSceneResources final
{
	FrameGraphTextureHandle Sky = {};
	RenderSceneGpuResources Scene = {};
};

struct RenderFrameGraphResources final
{
	RenderFrameGraphTransientResources Transient = {};
	RenderFrameGraphImportedSceneResources ImportedScene = {};
	FrameGraphTextureHandle BackBuffer = {};
	FrameGraphAccelerationStructureHandle SceneTlas = {};
	FrameHistoryResourceLayout History = {};
};

RenderFrameGraphResources CreateRenderFrameGraphResources(FrameGraph& graph, const RenderFrameGraphSettings& settings);
