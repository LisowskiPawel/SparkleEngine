#include "PCH.h"
#include "Settings/EngineRenderingSettingsControls.h"

#include "View/ViewportDisplayCVars.h"
#include "RayReconstruction/RayReconstructionSettings.h"
#include "Debug/RendererCVars.h"
#include "Renderer/Public/Settings/EngineRenderingSettings.h"
#include "RHI/Public/CVars/RHICVars.h"
#include "Upscaling/UpscalerSettings.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <functional>
#include <type_traits>

template <typename TState, typename TVisitor> static void VisitControlledSettings(TState& state, TVisitor&& visit)
{
	visit(CVarVSync, state.bVSync);
	visit(CVarPreferHighPerformanceAdapter, state.bPreferHighPerformanceAdapter);
	visit(CVarToneMapper, state.ToneMapper);
	visit(CVarExposureMode, state.Exposure.Mode);
	visit(CVarExposureMeteringMethod, state.Exposure.MeteringMethod);
	visit(CVarManualExposure, state.Exposure.ManualExposure);
	visit(CVarExposureCompensation, state.Exposure.Compensation);
	visit(CVarExposureTargetLuminance, state.Exposure.TargetLuminance);
	visit(CVarExposureMin, state.Exposure.Minimum);
	visit(CVarExposureMax, state.Exposure.Maximum);
	visit(CVarExposureAdaptationSpeedUp, state.Exposure.AdaptationSpeedUp);
	visit(CVarExposureAdaptationSpeedDown, state.Exposure.AdaptationSpeedDown);
	visit(CVarRendererMeshAutoBatching, state.bMeshAutoBatching);
	visit(CVarUpscalerProvider, state.UpscalerProvider);
	visit(CVarUpscalerQualityMode, state.UpscalerQualityMode);
	visit(CVarRayReconstructionMode, state.RayReconstructionMode);
	visit(CVarGBufferAlgorithm, state.SelectedGBufferAlgorithm);
	visit(CVarRayTracingTlasRefit, state.bRefitTlas);
}

EngineRenderingSettingsState CaptureEngineRenderingSettings() noexcept
{
	EngineRenderingSettingsState state;
	VisitControlledSettings(state, [](const auto& cvar, auto& value) noexcept { value = cvar.Get(); });
	return state;
}

void ApplyEngineRenderingSettings(const EngineRenderingSettingsState& state) noexcept
{
	VisitControlledSettings(
	    state,
	    [](auto& cvar, const auto& value) noexcept
	    {
		    if (cvar.Get() != value)
		    {
			    cvar.Set(value);
		    }
	    });
}

namespace EngineRenderingConfig
{
	static constexpr std::string_view Section = "[/Script/SparkleRenderer.EngineRenderingSettings]";
	using ConfigLineVisitor = std::function<void(std::string_view, Strings::SectionedTextLine, bool)>;

	static void VisitConfigLines(std::string_view document, const ConfigLineVisitor& visit)
	{
		bool bInRenderingSection = false;
		while (!document.empty())
		{
			const auto newline = document.find('\n');
			const auto line = document.substr(0, newline);
			const auto field = Strings::ReadSectionedTextLine(line);
			if (field.Kind == Strings::SectionedTextLineKind::Section)
			{
				bInRenderingSection = field.Key == Section;
			}
			visit(line, field, bInRenderingSection);
			document = newline == std::string_view::npos ? std::string_view{} : document.substr(newline + 1);
		}
	}
}

void EngineRenderingConfig::Apply(std::string_view document)
{
	auto state = CaptureEngineRenderingSettings();
	bool bHasSettings = false;
	VisitConfigLines(
	    document,
	    [&](std::string_view line, Strings::SectionedTextLine field, bool bInRenderingSection)
	    {
		    using Kind = Strings::SectionedTextLineKind;
		    if (!bInRenderingSection)
		    {
			    return;
		    }
		    if (field.Kind == Kind::Malformed)
		    {
			    throw Diagnostics::Error("Expected key=value: " + std::string(Strings::TrimAsciiWhitespace(line)));
		    }
		    if (field.Kind == Kind::Field)
		    {
			    VisitControlledSettings(
			        state,
			        [&](const auto& cvar, auto& value)
			        {
				        if (field.Key == cvar.GetName())
				        {
					        if (const char* error = cvar.ParseValue(field.Value, value))
					        {
						        throw Diagnostics::Error("Invalid " + std::string(field.Key) + ": " + error);
					        }
					        bHasSettings = true;
				        }
			        });
		    }
	    });

	if (!bHasSettings)
	{
		throw Diagnostics::Error("No valid rendering settings");
	}
	ApplyEngineRenderingSettings(state);
}

std::string EngineRenderingConfig::ReplaceSection(std::string_view document, const EngineRenderingSettingsState& state)
{
	std::string output;
	VisitConfigLines(
	    document,
	    [&output](std::string_view line, Strings::SectionedTextLine, bool bInRenderingSection)
	    {
		    if (!bInRenderingSection)
		    {
			    output.append(line).push_back('\n');
		    }
	    });
	output.append(Section).push_back('\n');
	VisitControlledSettings(
	    state,
	    [&](const auto& cvar, auto value)
	    {
		    output.append(cvar.GetName()).push_back('=');
		    if constexpr (std::is_enum_v<decltype(value)>)
		    {
			    output += std::to_string(static_cast<std::underlying_type_t<decltype(value)>>(value));
		    }
		    else
		    {
			    output += std::to_string(value);
		    }
		    output.push_back('\n');
	    });

	return output;
}
