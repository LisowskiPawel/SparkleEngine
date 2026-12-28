// Builds the root signature that realizes a binding layout in D3D12.

#pragma once

#include "RHI/Public/Bindings/RhiBindingLayout.h"

#include <d3d12.h>
#include <memory>
#include <vector>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

class D3D12Device;

class D3D12BindingLayout final : public RhiBindingLayout
{
public:
	D3D12BindingLayout(ComPtr<ID3D12RootSignature> rootSignature, std::vector<RhiBindingLayoutItem> bindings) noexcept;

	D3D12BindingLayout(const D3D12BindingLayout&) = delete;
	D3D12BindingLayout& operator=(const D3D12BindingLayout&) = delete;
	D3D12BindingLayout(D3D12BindingLayout&&) = delete;
	D3D12BindingLayout& operator=(D3D12BindingLayout&&) = delete;

	ID3D12RootSignature* GetRootSignature() const noexcept
	{
		auto rootSignature = m_rootSignature.Get();
		return rootSignature;
	}

private:
	ComPtr<ID3D12RootSignature> m_rootSignature;
};

std::unique_ptr<D3D12BindingLayout> CompileD3D12BindingLayout(D3D12Device& device, const RhiBindingLayoutDesc& desc);
