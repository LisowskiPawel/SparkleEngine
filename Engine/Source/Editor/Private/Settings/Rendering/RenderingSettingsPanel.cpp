// The rendering part of the settings window: which rendering settings the user can change and how they are grouped.

#include "Settings/Rendering/RenderingSettingsPanel.h"

#include "Core/Public/Strings/StringUtils.h"
#include "Renderer/Public/Settings/EngineRenderingDisplayTypes.h"
#include "Renderer/Public/Settings/EngineRenderingRayReconstructionTypes.h"
#include "Renderer/Public/Settings/EngineRenderingRayTracingTypes.h"
#include "Renderer/Public/Settings/EngineRenderingUpscalingTypes.h"
#include "Settings/ConsoleVariableWidgets.h"
#include "Settings/Rendering/ExposureSettingsEditor.h"

#include <imgui.h>

static constexpr ComboOption ToneMapperOptions[] = {
	{"Reinhard", static_cast<int>(EngineToneMapper::Reinhard)},
	{"ACES approximate", static_cast<int>(EngineToneMapper::AcesApprox)},
	{"ACES fitted filmic", static_cast<int>(EngineToneMapper::AcesFilmic)},
};

static constexpr ComboOption UpscalerProviderOptions[] = {
	{"Linear", static_cast<int>(UpscalerProviderKind::Linear)},
	{"NVIDIA DLSS", static_cast<int>(UpscalerProviderKind::NvidiaDlss)},
};

static constexpr ComboOption UpscalerQualityOptions[] = {
	{"Native AA", static_cast<int>(UpscalerQualityMode::NativeAA)},
	{"Quality", static_cast<int>(UpscalerQualityMode::Quality)},
	{"Balanced", static_cast<int>(UpscalerQualityMode::Balanced)},
	{"Performance", static_cast<int>(UpscalerQualityMode::Performance)},
	{"Ultra performance", static_cast<int>(UpscalerQualityMode::UltraPerformance)},
};

static constexpr ComboOption GBufferAlgorithmOptions[] = {
	{"Rasterized", static_cast<int>(GBufferAlgorithm::Rasterized)},
	{"Ray tracing", static_cast<int>(GBufferAlgorithm::RayTracing)},
};

static constexpr ComboOption RayReconstructionOptions[] = {
	{"Off", static_cast<int>(EngineRayReconstructionMode::Off)},
	{"NVIDIA DLSS Ray Reconstruction", static_cast<int>(EngineRayReconstructionMode::NvidiaDlssRayReconstruction)},
};

static bool BeginRenderingSection(std::string_view filter, const char* heading, std::string_view keywords, bool& bFoundSection)
{
	const bool bMatches = Strings::ContainsIgnoreCase(heading, filter) || Strings::ContainsIgnoreCase(keywords, filter);
	if (!bMatches)
	{
		return false;
	}

	bFoundSection = true;
	constexpr ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth;
	return ImGui::TreeNodeEx(heading, flags);
}

static void DrawPresentationSettings(std::string_view filter, CVarControlRequest& edits, bool& bFoundSection)
{
	if (BeginRenderingSection(filter, "Display", "vsync high-performance adapter gpu", bFoundSection))
	{
		DrawConsoleVariableCheckbox("VSync", "r.VSync", edits);
		DrawConsoleVariableCheckbox("Prefer high-performance adapter", "r.PreferHighPerformanceAdapter", edits);
		ImGui::TreePop();
	}
	if (BeginRenderingSection(filter, "Exposure", "exposure mode manual automatic metering histogram downsample pyramid compensation ev luminance minimum maximum adaptation", bFoundSection))
	{
		ExposureSettingsEditor::DrawSettings(edits);
		ImGui::TreePop();
	}
	if (BeginRenderingSection(filter, "Tone Mapping", "tone mapper aces reinhard filmic", bFoundSection))
	{
		DrawConsoleVariableCombo("Tone mapper", "r.ToneMapper", ToneMapperOptions, edits);
		ImGui::TreePop();
	}
	if (BeginRenderingSection(filter, "Upscaling", "provider linear dlss quality native aa balanced performance", bFoundSection))
	{
		DrawConsoleVariableCombo("Provider", "r.Upscaler.Provider", UpscalerProviderOptions, edits);
		DrawConsoleVariableCombo("Quality mode", "r.Upscaler.QualityMode", UpscalerQualityOptions, edits);
		ImGui::TreePop();
	}
}

static void DrawSceneRenderingSettings(std::string_view filter, CVarControlRequest& edits, bool& bFoundSection)
{
	if (BeginRenderingSection(filter, "Geometry", "gbuffer rasterized ray tracing mesh auto batching", bFoundSection))
	{
		DrawConsoleVariableCombo("GBuffer algorithm", "r.GBuffer.Algorithm", GBufferAlgorithmOptions, edits);
		DrawConsoleVariableCheckbox("Mesh auto batching", "r.MeshAutoBatching", edits);
		ImGui::TreePop();
	}
	if (BeginRenderingSection(filter, "Ray Reconstruction", "mode dlss", bFoundSection))
	{
		DrawConsoleVariableCombo("Mode", "r.RayReconstruction.Mode", RayReconstructionOptions, edits);
		ImGui::TreePop();
	}
	if (BeginRenderingSection(filter, "Ray Tracing Scene", "tlas refit acceleration structure", bFoundSection))
	{
		DrawConsoleVariableCheckbox("Refit TLAS", "r.RayTracing.Tlas.Refit", edits);
		ImGui::TreePop();
	}
}

void DrawRenderingSettings(std::string_view filter, CVarControlRequest& edits)
{
	bool bFoundSection = false;
	ImGui::PushID(filter.empty() ? "AllSettings" : "FilteredSettings");
	DrawPresentationSettings(filter, edits, bFoundSection);
	DrawSceneRenderingSettings(filter, edits, bFoundSection);
	ImGui::PopID();

	if (!bFoundSection)
	{
		ImGui::TextDisabled("No matching rendering settings.");
	}
}
