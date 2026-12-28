// Builds the D3D12 ray-tracing state object from shader libraries and hit groups and resolves its shader identifiers.

#pragma once

#include "RHI/Public/RayTracing/RhiRayTracingPipelineDesc.h"

#include <d3d12.h>
#include <string_view>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

class D3D12Device;

class D3D12RayTracingPipeline final : public RhiRayTracingPipeline
{
public:
	D3D12RayTracingPipeline(D3D12Device& device, const RhiRayTracingPipelineDesc& desc);

	ID3D12StateObject* GetStateObject() const noexcept
	{
		auto stateObject = m_stateObject.Get();
		return stateObject;
	}

	std::span<const std::byte> FindShaderIdentifier(std::string_view exportName) const noexcept override;

private:
	ComPtr<ID3D12StateObject> m_stateObject;
	ComPtr<ID3D12StateObjectProperties> m_properties;
};
