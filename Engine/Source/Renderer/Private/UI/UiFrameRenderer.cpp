// Draws the frame's UI over the presented image and makes the viewport's image available to it.

#include "UI/UiFrameRenderer.h"

#include "FrameGraph/Resources/PooledResource.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Device/DynamicRhi.h"
#include "RHI/Public/Device/RhiDeviceResources.h"
#include "RHI/Public/Presentation/RhiPresentationService.h"
#include "RHI/Public/UI/ImGuiRendererBackend.h"
#include "UI/UiRenderPacketPlayer.h"

UiFrameRenderer::UiFrameRenderer(RhiDeviceResources& deviceResources, bool bUiEnabled) :
	m_deviceResources(deviceResources),
	m_backend(deviceResources.GetDynamicRhi().GetImGuiRendererBackend())
{
	if (bUiEnabled)
	{
		m_backend.Initialize();
		m_packetPlayer = std::make_unique<UiRenderPacketPlayer>();
	}
}

UiFrameRenderer::~UiFrameRenderer() noexcept
{
	if (m_packetPlayer)
	{
		m_packetPlayer->ReleaseTextures(m_backend);
		m_backend.Shutdown();
	}
}

void UiFrameRenderer::ReceiveTextures(const UiRenderPacket& packet)
{
	if (m_packetPlayer)
	{
		m_packetPlayer->ReceiveTextures(packet);
	}
}

void UiFrameRenderer::BeginFrame() noexcept
{
	if (m_packetPlayer)
	{
		m_backend.BeginFrame();
	}
}

void UiFrameRenderer::Render(const UiRenderPacket& packet, PooledResource* viewportTexture) noexcept
{
	if (!m_packetPlayer)
	{
		return;
	}
	m_packetPlayer->UpdateTextures(m_backend);
	if (!packet.HasDrawData())
	{
		return;
	}

	std::uint64_t viewportTextureId = 0;
	if (viewportTexture != nullptr)
	{
		TransitionViewport(*viewportTexture, RhiResourceState::ShaderResource);
		viewportTextureId = m_backend.ResolveTextureId(viewportTexture->GetShaderResourceView());
	}

	constexpr float clearColor[4] = {0.06f, 0.06f, 0.07f, 1.0f};
	RhiPresentationService& presentation = m_deviceResources.GetDynamicRhi().GetPresentationService();
	RhiCommandList& commandList = m_deviceResources.GetCurrentGraphicsCommandList();
	presentation.BeginPresentRenderPass(commandList, clearColor);
	m_packetPlayer->Render(packet, viewportTextureId, m_backend, commandList);
	presentation.EndPresentRenderPass();

	if (viewportTexture != nullptr)
	{
		TransitionViewport(*viewportTexture, RhiResourceState::Common);
	}
}

void UiFrameRenderer::TransitionViewport(PooledResource& texture, RhiResourceState after) noexcept
{
	const RhiResourceState before = texture.GetState();
	if (before != after)
	{
		m_deviceResources.GetCurrentGraphicsCommandList().TransitionResource(texture.GetResource(), before, after);
		texture.SetState(after);
	}
}
