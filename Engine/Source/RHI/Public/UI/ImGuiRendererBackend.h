// Draws ImGui data through the native renderer that ImGui ships for the active graphics API.

#pragma once

#include "RHI/Public/Descriptors/RhiDescriptorHandles.h"
#include "RHI/Public/RHIAPI.h"

#include <cstdint>

class RhiCommandList;
struct ImDrawData;
struct ImGuiContext;
struct ImTextureData;

class SPARKLE_RHI_API ImGuiRendererBackend
{
public:
	virtual ~ImGuiRendererBackend() noexcept = default;

	ImGuiRendererBackend(const ImGuiRendererBackend&) = delete;
	ImGuiRendererBackend& operator=(const ImGuiRendererBackend&) = delete;
	ImGuiRendererBackend(ImGuiRendererBackend&&) = delete;
	ImGuiRendererBackend& operator=(ImGuiRendererBackend&&) = delete;

	void Initialize();
	void BeginFrame() noexcept;
	std::uint64_t ResolveTextureId(RhiGpuDescriptorHandle shaderResourceView) noexcept;
	void UpdateTexture(ImTextureData& texture) noexcept;
	void RenderDrawData(RhiCommandList& commandList, ImDrawData* drawData) noexcept;
	void Shutdown() noexcept;

protected:
	ImGuiRendererBackend() noexcept = default;

private:
	// Every hook runs with this backend's ImGui context current.
	virtual bool InitializeNative() = 0;
	virtual void BeginNativeFrame() noexcept = 0;
	virtual std::uint64_t ResolveNativeTextureId(RhiGpuDescriptorHandle shaderResourceView) noexcept = 0;
	virtual void UpdateNativeTexture(ImTextureData& texture) noexcept = 0;
	virtual void RenderNativeDrawData(RhiCommandList& commandList, ImDrawData* drawData) noexcept = 0;
	virtual void ShutdownNative() noexcept = 0;

	ImGuiContext* m_context = nullptr;
	bool m_bOwnsContext = false;
};
