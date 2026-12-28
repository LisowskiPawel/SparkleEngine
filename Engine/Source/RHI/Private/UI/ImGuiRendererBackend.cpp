// Draws ImGui data through the native renderer that ImGui ships for the active graphics API.

#include "RHI/Public/UI/ImGuiRendererBackend.h"

#include "Core/Public/Diagnostics/Verify.h"

#include <imgui.h>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_imguiRendererBackendLogger, "RHI.ImGui");

// The library works on a current context, which the calling thread may already use for something else.
static ImGuiContext* ReplaceCurrentContext(ImGuiContext* context) noexcept
{
	ImGuiContext* const previousContext = ImGui::GetCurrentContext();
	ImGui::SetCurrentContext(context);
	return previousContext;
}

void ImGuiRendererBackend::Initialize()
{
	const bool bHasContext = m_context != nullptr;
	if (bHasContext)
	{
		return;
	}

	m_context = ImGui::GetCurrentContext();
	m_bOwnsContext = m_context == nullptr;
	if (m_bOwnsContext)
	{
		m_context = ImGui::CreateContext();
	}

	ImGuiContext* const previousContext = ReplaceCurrentContext(m_context);
	const bool bInitializeNative = InitializeNative();
	if (!bInitializeNative)
	{
		Diagnostics::Fatal(g_imguiRendererBackendLogger, __FILE__, __LINE__, "The native ImGui renderer failed to initialize.");
	}

	ImGui::SetCurrentContext(previousContext);
}

void ImGuiRendererBackend::BeginFrame() noexcept
{
	ImGuiContext* const previousContext = ReplaceCurrentContext(m_context);
	BeginNativeFrame();
	ImGui::SetCurrentContext(previousContext);
}

std::uint64_t ImGuiRendererBackend::ResolveTextureId(RhiGpuDescriptorHandle shaderResourceView) noexcept
{
	ImGuiContext* const previousContext = ReplaceCurrentContext(m_context);
	const std::uint64_t textureId = ResolveNativeTextureId(shaderResourceView);
	ImGui::SetCurrentContext(previousContext);
	return textureId;
}

void ImGuiRendererBackend::UpdateTexture(ImTextureData& texture) noexcept
{
	ImGuiContext* const previousContext = ReplaceCurrentContext(m_context);
	UpdateNativeTexture(texture);
	ImGui::SetCurrentContext(previousContext);
}

void ImGuiRendererBackend::RenderDrawData(RhiCommandList& commandList, ImDrawData* drawData) noexcept
{
	ImGuiContext* const previousContext = ReplaceCurrentContext(m_context);
	RenderNativeDrawData(commandList, drawData);
	ImGui::SetCurrentContext(previousContext);
}

void ImGuiRendererBackend::Shutdown() noexcept
{
	const bool bMissingContext = m_context == nullptr;
	if (bMissingContext)
	{
		return;
	}

	ImGuiContext* const previousContext = ReplaceCurrentContext(m_context);
	ShutdownNative();
	ImGui::SetCurrentContext(previousContext);
	if (m_bOwnsContext)
	{
		ImGui::DestroyContext(m_context);
	}

	m_context = nullptr;
}
