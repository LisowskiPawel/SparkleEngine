// The renderer as the rest of the engine sees it: the single entry point for submitting frames and making requests of it.

#pragma once

#include "Renderer/Public/RendererAPI.h"

#include <chrono>
#include <cstdint>
#include <future>
#include <memory>

class TaskLanes;
class Window;
class RendererFacadeState;
struct RenderFrameSubmission;
struct RendererGraphicsLaunch;
struct ViewportRenderRequest;
struct UiRenderPacket;
struct ViewportPresentationSnapshot;
struct ConsoleVariableControlRequest;
struct ConsoleVariableControlResult;
struct RhiTextureReadbackResult;
struct ExternalCaptureSnapshot;

class SPARKLE_RENDERER_API Renderer final
{
public:
	// Returns no renderer when the host closes during graphics preparation.
	static std::unique_ptr<Renderer> Create(Window& window, const RendererGraphicsLaunch& graphicsLaunch, const TaskLanes& tasks, bool bUiRenderPackets);
	~Renderer() noexcept;

	Renderer(const Renderer&) = delete;
	Renderer& operator=(const Renderer&) = delete;
	Renderer(Renderer&&) = delete;
	Renderer& operator=(Renderer&&) = delete;

	void SubmitViewportRenderRequest(ViewportRenderRequest request) noexcept;
	void SubmitRenderFrame(RenderFrameSubmission submission, std::chrono::duration<double> unscaledDelta) noexcept;
	void SubmitUiRenderPacket(UiRenderPacket packet) noexcept;
	void BeginSimulationFrame(std::uint64_t frameId) noexcept;
	void EndSimulationFrame(std::uint64_t frameId) noexcept;

	ViewportPresentationSnapshot GetViewportPresentation() const;
	ConsoleVariableControlResult ExecuteConsoleVariables(ConsoleVariableControlRequest request);

	void ReloadShaders();
	std::future<RhiTextureReadbackResult> RequestViewportCapture();

	void OnRender() noexcept;
	ExternalCaptureSnapshot ObserveExternalCapture() const;
	void RequestExternalCapture(std::uint64_t viewportGeneration) noexcept;

private:
	explicit Renderer(std::unique_ptr<RendererFacadeState> state) noexcept;

	std::unique_ptr<RendererFacadeState> m_state;
};
