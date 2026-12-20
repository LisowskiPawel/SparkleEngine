#pragma once

#include "Bindings/RenderBindingLayout.h"

#include <d3d12.h>
#include <memory>
#include <string>
#include <vector>
#include <wrl/client.h>

class D3D12Rhi;
class PassParameterLayout;

class D3D12BindingLayout final : public RenderBindingLayout
{
public:
	D3D12BindingLayout(
		const PassParameterLayout& parameterLayout,
		Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature,
		std::vector<CompiledBinding> bindings,
		std::vector<std::string> bindingNames) noexcept;

	D3D12BindingLayout(const D3D12BindingLayout&) = delete;
	D3D12BindingLayout& operator=(const D3D12BindingLayout&) = delete;
	D3D12BindingLayout(D3D12BindingLayout&&) = delete;
	D3D12BindingLayout& operator=(D3D12BindingLayout&&) = delete;

	ID3D12RootSignature* GetRootSignature() const noexcept { return m_rootSignature.Get(); }

private:
	Microsoft::WRL::ComPtr<ID3D12RootSignature> m_rootSignature;
};

std::unique_ptr<D3D12BindingLayout> CompileD3D12BindingLayout(D3D12Rhi& rhi, const RenderBindingLayoutCompileDesc& desc);
