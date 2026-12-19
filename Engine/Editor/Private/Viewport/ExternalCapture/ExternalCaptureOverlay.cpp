#include "Editor/Public/ExternalCapture/ExternalCaptureOverlay.h"
#include "Editor/Public/Icons/EditorIconService.h"
#include "EditorIconAssets.h"

#include <imgui.h>
#include <utility>

static const EditorIconAsset* GetCaptureIcon(ExternalCaptureProvider provider) noexcept
{
	using namespace EditorIconAssets::ExternalTools;
	switch (provider)
	{
		case ExternalCaptureProvider::Pix:
			return &Pix;
		case ExternalCaptureProvider::NsightGraphics:
			return &NsightGraphics;
		case ExternalCaptureProvider::RenderDoc:
			return &RenderDoc;
		default:
			return nullptr;
	}
}

static void DrawCaptureTooltip(const ExternalCaptureSnapshot& snapshot, const char* label)
{
	if (!ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
	{
		return;
	}

	ImGui::BeginTooltip();
	ImGui::Text("Capture a GPU frame with %s", label);
	if (snapshot.State == ExternalCaptureState::Queued || snapshot.State == ExternalCaptureState::Capturing)
	{
		ImGui::TextUnformatted("Capturing...");
	}
	else if (!snapshot.Message.empty())
	{
		ImGui::TextUnformatted(snapshot.Message.c_str());
	}
	ImGui::EndTooltip();
}

class ExternalCaptureOverlay final : public ViewportOverlay
{
public:
	explicit ExternalCaptureOverlay(std::unique_ptr<EditorExternalCaptureCommands> commands) noexcept :
	    m_commands(std::move(commands))
	{
	}

	float MeasureWidth() const noexcept override { return 2.0f * (ImGui::GetFontSize() + ImGui::GetStyle().FramePadding.y); }

	void Draw(EditorIconService& icons, bool bDisableInteraction) noexcept override;

private:
	std::unique_ptr<EditorExternalCaptureCommands> m_commands;
};

void ExternalCaptureOverlay::Draw(EditorIconService& icons, bool bDisableInteraction) noexcept
{
	const auto snapshot = m_commands->Observe();
	const auto* icon = GetCaptureIcon(snapshot.Provider);
	if (icon == nullptr)
	{
		return;
	}

	const char* label = ExternalCaptureProviderDisplayName(snapshot.Provider).data();
	ImGui::BeginDisabled(bDisableInteraction || !CanRequestExternalCapture(snapshot.State));
	if (icons.DrawButton(*icon, label, ImGui::GetFontSize() * 2.0f))
	{
		(void) m_commands->Request();
	}
	ImGui::EndDisabled();

	DrawCaptureTooltip(snapshot, label);
}

std::unique_ptr<ViewportOverlay> CreateExternalCaptureOverlay(std::unique_ptr<EditorExternalCaptureCommands> commands)
{
	if (commands == nullptr || commands->Observe().Provider == ExternalCaptureProvider::None)
	{
		return {};
	}

	return std::make_unique<ExternalCaptureOverlay>(std::move(commands));
}
