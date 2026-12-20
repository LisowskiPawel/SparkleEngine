#include "Settings/Rendering/RenderingSettingsPanel.h"

#include "Core/Public/Strings/StringUtils.h"
#include "Renderer/Public/Settings/EngineRenderingSettings.h"
#include "Settings/EngineRenderingSettingsController.h"
#include "Settings/Rendering/ExposureSettingsEditor.h"
#include "Settings/Rendering/RenderingSettingsUi.h"

#include <imgui.h>

using State = EngineRenderingSettingsState;
using namespace RenderingSettingsUi;

static bool BeginRenderingSection(std::string_view filter, const char* heading, std::string_view keywords, bool& bFoundSection)
{
	const bool bMatches = Strings::ContainsIgnoreCase(heading, filter) || Strings::ContainsIgnoreCase(keywords, filter);
	if (!bMatches)
	{
		return false;
	}
	bFoundSection = true;
	constexpr auto flags = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth;
	return ImGui::TreeNodeEx(heading, flags);
}

static bool DrawPresentationSettings(State& draft, std::string_view filter, bool& bFoundSection)
{
	bool bEdited = false;
	constexpr ComboOption<EngineToneMapper> toneMappers[] = {
		{"Reinhard", EngineToneMapper::Reinhard},
		{"ACES approximate", EngineToneMapper::AcesApprox},
		{"ACES fitted filmic", EngineToneMapper::AcesFilmic}
	};
	constexpr ComboOption<EUpscalerProviderKind> providers[] = {{"Linear", EUpscalerProviderKind::Linear}, {"NVIDIA DLSS", EUpscalerProviderKind::NvidiaDlss}};
	constexpr ComboOption<EUpscalerQualityMode> qualityModes[] = {
		{"Native AA", EUpscalerQualityMode::NativeAA},
		{"Quality", EUpscalerQualityMode::Quality},
		{"Balanced", EUpscalerQualityMode::Balanced},
		{"Performance", EUpscalerQualityMode::Performance},
		{"Ultra performance", EUpscalerQualityMode::UltraPerformance}
	};

	if (BeginRenderingSection(filter, "Display", "vsync high-performance adapter gpu", bFoundSection))
	{
		bEdited |= ImGui::Checkbox("VSync", &draft.bVSync);
		bEdited |= ImGui::Checkbox("Prefer high-performance adapter", &draft.bPreferHighPerformanceAdapter);
		ImGui::TreePop();
	}
	if (BeginRenderingSection(filter, "Exposure", "exposure mode manual automatic metering histogram downsample pyramid compensation ev luminance minimum maximum adaptation", bFoundSection))
	{
		bEdited |= ExposureSettingsEditor::DrawSettings(draft);
		ImGui::TreePop();
	}
	if (BeginRenderingSection(filter, "Tone Mapping", "tone mapper aces reinhard filmic", bFoundSection))
	{
		bEdited |= SelectOption("Tone mapper", draft.ToneMapper, toneMappers);
		ImGui::TreePop();
	}
	if (BeginRenderingSection(filter, "Upscaling", "provider linear dlss quality native aa balanced performance", bFoundSection))
	{
		bEdited |= SelectOption("Provider", draft.UpscalerProvider, providers);
		bEdited |= SelectOption("Quality mode", draft.UpscalerQualityMode, qualityModes);
		ImGui::TreePop();
	}
	return bEdited;
}

static bool DrawSceneRenderingSettings(State& draft, std::string_view filter, bool& bFoundSection)
{
	bool bEdited = false;
	constexpr ComboOption<GBufferAlgorithm> algorithms[] = {{"Rasterized", GBufferAlgorithm::Rasterized}, {"Ray tracing", GBufferAlgorithm::RayTracing}};
	constexpr ComboOption<EngineRayReconstructionMode> reconstructionModes[] = {
		{"Off", EngineRayReconstructionMode::Off},
		{"NVIDIA DLSS Ray Reconstruction", EngineRayReconstructionMode::NvidiaDlssRayReconstruction}
	};

	if (BeginRenderingSection(filter, "Geometry", "gbuffer rasterized ray tracing mesh auto batching", bFoundSection))
	{
		bEdited |= SelectOption("GBuffer algorithm", draft.SelectedGBufferAlgorithm, algorithms);
		bEdited |= ImGui::Checkbox("Mesh auto batching", &draft.bMeshAutoBatching);
		ImGui::TreePop();
	}
	if (BeginRenderingSection(filter, "Ray Reconstruction", "mode dlss", bFoundSection))
	{
		bEdited |= SelectOption("Mode", draft.RayReconstructionMode, reconstructionModes);
		ImGui::TreePop();
	}
	if (BeginRenderingSection(filter, "Ray Tracing Scene", "tlas refit acceleration structure", bFoundSection))
	{
		bEdited |= ImGui::Checkbox("Refit TLAS", &draft.bRefitTlas);
		ImGui::TreePop();
	}
	return bEdited;
}

void DrawRenderingSettings(EngineRenderingSettingsController& settings, bool bDisableInteraction, std::string_view filter)
{
	if (!settings.GetLastError().empty())
	{
		ImGui::TextWrapped("Settings were not saved: %s", settings.GetLastError().c_str());
		ImGui::Dummy(ImVec2(0.0f, 4.0f));
	}
	ImGui::BeginDisabled(bDisableInteraction);
	State draft = settings.GetState();
	bool bFoundSection = false;
	ImGui::PushID(filter.empty() ? "AllSettings" : "FilteredSettings");
	bool bEdited = DrawPresentationSettings(draft, filter, bFoundSection);
	bEdited |= DrawSceneRenderingSettings(draft, filter, bFoundSection);
	ImGui::PopID();

	if (!bFoundSection)
	{
		ImGui::TextDisabled("No matching rendering settings.");
	}

	ImGui::EndDisabled();
	if (bEdited)
	{
		settings.Commit(draft);
	}
}
