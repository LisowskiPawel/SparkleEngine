// What a view keeps from its previous frame, and whether the next frame may continue from it.

#pragma once

#include "GameFramework/Public/Rendering/RenderViewCameraData.h"
#include "Passes/FrameHistory.h"
#include "Renderer/Public/Viewport/ViewportContracts.h"

#include <DirectXMath.h>

#include <cstdint>

struct RenderView;

class RenderViewState final
{
public:
	RenderViewState() = default;

	RenderViewState(const RenderViewState&) = delete;
	RenderViewState& operator=(const RenderViewState&) = delete;

	void Invalidate() noexcept { m_bResetHistory = true; }

	// Empties the history when the frame shows something else than the previous one did.
	void BeginFrame(const ViewportRenderRequest& request, const RenderViewCameraData& camera) noexcept;
	// Relates the frame's view to the previous frame's and keeps it for the next.
	void UpdateTemporal(RenderView& view, std::uint64_t frameId, bool bJittered) noexcept;

	// What the render features stored last frame for this view.
	FrameHistory& GetHistory() noexcept { return m_history; }

private:
	// What the previous frame was rendered with: reprojected into the next frame while that frame continues from it.
	std::uint64_t m_previousViewportId = 0u;
	RenderViewMode m_previousMode = RenderViewMode::Lit;
	RenderViewCameraData m_previousCamera;
	DirectX::XMFLOAT4X4 m_previousWorldToViewMatrix = {};
	DirectX::XMFLOAT4X4 m_previousViewToClipMatrix = {};
	DirectX::XMFLOAT4X4 m_previousWorldToClipMatrix = {};
	DirectX::XMFLOAT2 m_previousJitterNdc = {};
	bool m_bResetHistory = true;
	bool m_bContinuesPreviousFrame = false;
	FrameHistory m_history;
};
