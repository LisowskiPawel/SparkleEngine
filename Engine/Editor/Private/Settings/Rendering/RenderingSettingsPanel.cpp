#include "Settings/Rendering/RenderingSettingsPanel.h"

#include "Settings/Rendering/ExposureSettingsEditor.h"
#include "Settings/Rendering/RenderingSettingsUi.h"
#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
  #include "Viewport/ExternalCapture/ExternalCaptureSettingsSection.h"
#endif

#include <imgui.h>

using State = EngineRenderingSettingsState;
using namespace RenderingSettingsUi;

static void DrawPresentationSettings(EngineRenderingSettingsController& settings, const char* filter)
{
	constexpr ComboOption<EngineToneMapper> toneMappers[] = {
	    {"Reinhard", EngineToneMapper::Reinhard},
	    {"ACES approximate", EngineToneMapper::AcesApprox},
	    {"ACES fitted filmic", EngineToneMapper::AcesFilmic}};
	constexpr ComboOption<EUpscalerProviderKind> providers[] = {{"Linear", EUpscalerProviderKind::Linear}, {"NVIDIA DLSS", EUpscalerProviderKind::NvidiaDlss}};
	constexpr ComboOption<EUpscalerQualityMode> qualityModes[] = {
	    {"Native AA", EUpscalerQualityMode::NativeAA},
	    {"Quality", EUpscalerQualityMode::Quality},
	    {"Balanced", EUpscalerQualityMode::Balanced},
	    {"Performance", EUpscalerQualityMode::Performance},
	    {"Ultra performance", EUpscalerQualityMode::UltraPerformance}};

	if (BeginSettingsCategory(filter, "Display", "vsync high-performance adapter gpu"))
	{
		DrawBoolean("VSync", settings, &State::bVSync);
		DrawBoolean("Prefer high-performance adapter", settings, &State::bPreferHighPerformanceAdapter);
	}
	const bool bExposureOpen = BeginSettingsCategory(filter, "Exposure", "automatic manual metering downsample pyramid compensation ev luminance min max adapt speed");
	if (bExposureOpen)
	{
		ExposureSettingsEditor::DrawSettings(settings);
	}
	if (BeginSettingsCategory(filter, "Tone Mapping", "aces reinhard filmic"))
	{
		DrawOption("Tone mapper", settings, &State::ToneMapper, toneMappers);
	}
	if (BeginSettingsCategory(filter, "Upscaling", "bilinear dlss quality native aa balanced performance"))
	{
		DrawOption("Provider", settings, &State::UpscalerProvider, providers);
		DrawOption("Quality mode", settings, &State::UpscalerQualityMode, qualityModes);
	}
}

static void DrawSceneRenderingSettings(EngineRenderingSettingsController& settings, const char* filter)
{
	constexpr ComboOption<GBufferAlgorithm> algorithms[] = {{"Rasterized", GBufferAlgorithm::Rasterized}, {"Ray tracing", GBufferAlgorithm::RayTracing}};
	constexpr ComboOption<EngineRayReconstructionMode> reconstructionModes[] = {
	    {"Off", EngineRayReconstructionMode::Off},
	    {"NVIDIA DLSS Ray Reconstruction", EngineRayReconstructionMode::NvidiaDlssRayReconstruction}};

	if (BeginSettingsCategory(filter, "Geometry", "gbuffer ray tracing mesh auto batching"))
	{
		DrawOption("GBuffer algorithm", settings, &State::SelectedGBufferAlgorithm, algorithms);
		DrawBoolean("Mesh auto batching", settings, &State::bMeshAutoBatching);
	}
	if (BeginSettingsCategory(filter, "Ray Reconstruction", "dlss indirect specular diffuse"))
	{
		DrawOption("Mode", settings, &State::RayReconstructionMode, reconstructionModes);
	}
	if (BeginSettingsCategory(filter, "Ray Tracing Scene", "tlas refit acceleration structure"))
	{
		DrawBoolean("Refit TLAS", settings, &State::bRefitTlas);
	}
}

void DrawRenderingSettings(EngineRenderingSettingsController& settings, bool bDisableInteraction, const char* filterText)
{
	if (!settings.GetLastError().empty())
	{
		ImGui::TextWrapped("Settings were not saved: %s", settings.GetLastError().c_str());
		ImGui::Dummy(ImVec2(0.0f, 4.0f));
	}
	ImGui::BeginDisabled(bDisableInteraction);
	DrawPresentationSettings(settings, filterText);
	DrawSceneRenderingSettings(settings, filterText);
#if SPARKLE_TARGET_EDITOR && !SPARKLE_BUILD_SHIPPING
	DrawExternalCaptureSettingsSection(settings, filterText);
#endif

	ImGui::EndDisabled();
}
