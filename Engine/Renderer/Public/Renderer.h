#pragma once

#include "RendererAPI.h"
#include "Concurrency/RendererExecutionConfig.h"

#include <chrono>
#include <cstdint>
#include <future>
#include <memory>

class Window;
class RendererFacadeState;
struct RenderFrameSubmission;
struct RendererGraphicsLaunch;
struct ViewportRenderRequest;
struct UiRenderPacket;
struct EngineRenderingSettingsState;
struct ViewportPresentationSnapshot;
struct CVarControlRequest;
struct CVarControlResult;
struct RhiCaptureReadback;
struct ExternalCaptureSnapshot;

class SPARKLE_RENDERER_API Renderer final
{
public:
	// Returns no renderer when the host closes during graphics preparation.
	static std::unique_ptr<Renderer> Create(Window& window, RendererGraphicsLaunch graphicsLaunch, RendererExecutionConfig config);
	~Renderer() noexcept;

	Renderer(const Renderer&) = delete;
	Renderer& operator=(const Renderer&) = delete;
	Renderer(Renderer&&) = delete;
	Renderer& operator=(Renderer&&) = delete;

	void SubmitViewportRenderRequest(ViewportRenderRequest request) noexcept;
	void SubmitRenderFrame(RenderFrameSubmission submission, std::chrono::duration<double> unscaledDelta) noexcept;
	void SubmitUiRenderPacket(UiRenderPacket packet) noexcept;
	void SubmitRenderingSettings(EngineRenderingSettingsState settings) noexcept;
	void BeginSimulationFrame(std::uint64_t frameId) noexcept;
	void EndSimulationFrame(std::uint64_t frameId) noexcept;

	ViewportPresentationSnapshot GetViewportPresentation() const;
	EngineRenderingSettingsState CaptureRenderingSettings() const;
	CVarControlResult ExecuteConsoleVariables(CVarControlRequest request);

	void ReloadShaders();
	std::uint64_t GetShaderGeneration() const noexcept;
	std::future<RhiCaptureReadback> RequestViewportCapture();

	void OnRender() noexcept;
	ExternalCaptureSnapshot ObserveExternalCapture() const;
	void RequestExternalCapture(std::uint64_t viewportGeneration) noexcept;

private:
	explicit Renderer(std::unique_ptr<RendererFacadeState> state) noexcept;

	std::unique_ptr<RendererFacadeState> m_state;
};
