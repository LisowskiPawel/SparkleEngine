#pragma once

#include "FrameGraph/FrameGraphTextureHandle.h"

class FrameGraphBuilder;
struct RenderFrame;
struct RenderFrameGraphResources;
struct RenderFrameGraphSettings;

FrameGraphTextureHandle AddPresentationPasses(
	FrameGraphBuilder& builder,
	const RenderFrame& frame,
	const RenderFrameGraphSettings& settings,
	FrameGraphTextureHandle resolvedSceneColor,
	const RenderFrameGraphResources& resources);
