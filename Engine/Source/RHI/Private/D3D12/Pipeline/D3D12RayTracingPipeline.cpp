// Builds the D3D12 ray-tracing state object from shader libraries and hit groups and resolves its shader identifiers.

#include "D3D12/Pipeline/D3D12RayTracingPipeline.h"

#include "Core/Public/Diagnostics/Error.h"
#include "D3D12/Device/D3D12Device.h"
#include "D3D12/Pipeline/D3D12BindingLayout.h"
#include "Core/Public/Strings/StringUtils.h"
#include "RHI/Public/Shaders/ResolvedShader.h"

#include <format>
#include <string>
#include <vector>

class D3D12RayTracingPipelineAssembly final
{
public:
	explicit D3D12RayTracingPipelineAssembly(const RhiRayTracingPipelineDesc& desc)
	{
		ReserveSubobjects(desc);
		BuildShaderLibraries(desc);
		BuildHitGroups(desc);
		BuildPipelineConfiguration(desc);
	}

	D3D12RayTracingPipelineAssembly(const D3D12RayTracingPipelineAssembly&) = delete;
	D3D12RayTracingPipelineAssembly& operator=(const D3D12RayTracingPipelineAssembly&) = delete;
	D3D12RayTracingPipelineAssembly(D3D12RayTracingPipelineAssembly&&) = delete;
	D3D12RayTracingPipelineAssembly& operator=(D3D12RayTracingPipelineAssembly&&) = delete;

	D3D12_STATE_OBJECT_DESC BuildDesc() const noexcept
	{
		auto desc = D3D12_STATE_OBJECT_DESC{.Type = D3D12_STATE_OBJECT_TYPE_RAYTRACING_PIPELINE, .NumSubobjects = static_cast<UINT>(m_subobjects.size()), .pSubobjects = m_subobjects.data()};
		return desc;
	}

private:
	void ReserveSubobjects(const RhiRayTracingPipelineDesc& desc)
	{
		const auto shaderExportCount = desc.ShaderExports.size();
		m_exportNames.reserve(shaderExportCount);
		m_exportDescs.reserve(desc.ShaderExports.size());
		m_libraryDescs.reserve(desc.ShaderExports.size());
		const auto hitGroupCount = desc.HitGroups.size();
		m_hitGroupNames.reserve(hitGroupCount);
		m_closestHitNames.reserve(desc.HitGroups.size());
		m_anyHitNames.reserve(desc.HitGroups.size());
		m_hitGroupDescs.reserve(desc.HitGroups.size());
		m_subobjects.reserve(desc.ShaderExports.size() + desc.HitGroups.size() + 3);
	}

	void BuildShaderLibraries(const RhiRayTracingPipelineDesc& desc)
	{
		for (const RhiRayTracingShaderExportDesc& shaderExport : desc.ShaderExports)
		{
			const ShaderBytecode bytecode = shaderExport.Shader->GetBytecode();
			const bool bInvalidExport = shaderExport.Shader->Entry->BinaryFormat != ShaderBinaryFormat::Dxil || !bytecode.IsValid();
			if (bInvalidExport)
			{
				throw Diagnostics::Error("D3D12 ray-tracing pipeline requires valid DXIL library code.");
			}

			const std::wstring shaderExportWide = Strings::ToWide(shaderExport.ExportName);
			m_exportNames.push_back(shaderExportWide);
			m_exportDescs.push_back(D3D12_EXPORT_DESC{.Name = m_exportNames.back().c_str(), .ExportToRename = nullptr, .Flags = D3D12_EXPORT_FLAG_NONE});

			m_libraryDescs.push_back(
				D3D12_DXIL_LIBRARY_DESC{.DXILLibrary = D3D12_SHADER_BYTECODE{.pShaderBytecode = bytecode.Data, .BytecodeLength = bytecode.Size}, .NumExports = 1, .pExports = &m_exportDescs.back()});

			m_subobjects.push_back(D3D12_STATE_SUBOBJECT{.Type = D3D12_STATE_SUBOBJECT_TYPE_DXIL_LIBRARY, .pDesc = &m_libraryDescs.back()});
		}
	}

	void BuildHitGroups(const RhiRayTracingPipelineDesc& desc)
	{
		for (const RhiRayTracingHitGroupDesc& hitGroup : desc.HitGroups)
		{
			const std::wstring hitGroupWide = Strings::ToWide(hitGroup.ExportName);
			m_hitGroupNames.push_back(hitGroupWide);

			auto closestHitName = Strings::ToWide(hitGroup.ClosestHitExport);
			m_closestHitNames.push_back(std::move(closestHitName));

			auto anyHitName = Strings::ToWide(hitGroup.AnyHitExport);
			m_anyHitNames.push_back(std::move(anyHitName));

			m_hitGroupDescs.push_back(
				D3D12_HIT_GROUP_DESC{
					.HitGroupExport = m_hitGroupNames.back().c_str(),
					.Type = D3D12_HIT_GROUP_TYPE_TRIANGLES,
					.AnyHitShaderImport = hitGroup.AnyHitExport.empty() ? nullptr : m_anyHitNames.back().c_str(),
					.ClosestHitShaderImport = m_closestHitNames.back().c_str()});

			m_subobjects.push_back(D3D12_STATE_SUBOBJECT{.Type = D3D12_STATE_SUBOBJECT_TYPE_HIT_GROUP, .pDesc = &m_hitGroupDescs.back()});
		}
	}

	void BuildPipelineConfiguration(const RhiRayTracingPipelineDesc& desc)
	{
		m_shaderConfig = D3D12_RAYTRACING_SHADER_CONFIG{.MaxPayloadSizeInBytes = desc.MaxPayloadSizeInBytes, .MaxAttributeSizeInBytes = desc.MaxAttributeSizeInBytes};
		m_subobjects.push_back(D3D12_STATE_SUBOBJECT{.Type = D3D12_STATE_SUBOBJECT_TYPE_RAYTRACING_SHADER_CONFIG, .pDesc = &m_shaderConfig});
		m_globalRootSignature = static_cast<const D3D12BindingLayout*>(desc.GlobalBindingLayout)->GetRootSignature();
		m_subobjects.push_back(D3D12_STATE_SUBOBJECT{.Type = D3D12_STATE_SUBOBJECT_TYPE_GLOBAL_ROOT_SIGNATURE, .pDesc = &m_globalRootSignature});
		m_pipelineConfig = D3D12_RAYTRACING_PIPELINE_CONFIG{.MaxTraceRecursionDepth = desc.MaxRecursionDepth};
		m_subobjects.push_back(D3D12_STATE_SUBOBJECT{.Type = D3D12_STATE_SUBOBJECT_TYPE_RAYTRACING_PIPELINE_CONFIG, .pDesc = &m_pipelineConfig});
	}

	std::vector<std::wstring> m_exportNames;
	std::vector<D3D12_EXPORT_DESC> m_exportDescs;
	std::vector<D3D12_DXIL_LIBRARY_DESC> m_libraryDescs;
	std::vector<std::wstring> m_hitGroupNames;
	std::vector<std::wstring> m_closestHitNames;
	std::vector<std::wstring> m_anyHitNames;
	std::vector<D3D12_HIT_GROUP_DESC> m_hitGroupDescs;
	D3D12_RAYTRACING_SHADER_CONFIG m_shaderConfig = {};
	ID3D12RootSignature* m_globalRootSignature = nullptr;
	D3D12_RAYTRACING_PIPELINE_CONFIG m_pipelineConfig = {};
	std::vector<D3D12_STATE_SUBOBJECT> m_subobjects;
};

static void CreateD3D12RayTracingPipeline(D3D12Device& device, const RhiRayTracingPipelineDesc& desc, ComPtr<ID3D12StateObject>& stateObject, ComPtr<ID3D12StateObjectProperties>& properties)
{
	D3D12RayTracingPipelineAssembly assembly(desc);
	const D3D12_STATE_OBJECT_DESC stateObjectDesc = assembly.BuildDesc();
	const HRESULT result = device.GetNativeDevice()->CreateStateObject(&stateObjectDesc, IID_PPV_ARGS(stateObject.ReleaseAndGetAddressOf()));
	const bool bStateObjectCreated = SUCCEEDED(result) && stateObject;
	const bool bPropertiesResolved = bStateObjectCreated && SUCCEEDED(stateObject.As(&properties));
	const bool bPropertiesAvailable = bPropertiesResolved && properties;
	if (!bPropertiesAvailable)
	{
		const std::string message = std::format("D3D12 ray-tracing state-object creation failed: 0x{:08X}.", static_cast<unsigned>(result));
		throw Diagnostics::Error(message);
	}
}

D3D12RayTracingPipeline::D3D12RayTracingPipeline(D3D12Device& device, const RhiRayTracingPipelineDesc& desc) :
	RhiRayTracingPipeline(desc, device.GetRayTracingCapabilities())
{
	CreateD3D12RayTracingPipeline(device, desc, m_stateObject, m_properties);
	const bool bHasDebugName = desc.DebugName != nullptr;
	if (bHasDebugName)
	{
		m_stateObject->SetName(desc.DebugName);
	}
}

std::span<const std::byte> D3D12RayTracingPipeline::FindShaderIdentifier(std::string_view exportName) const noexcept
{
	const std::wstring wideName = Strings::ToWide(exportName);
	auto* const wideNameText = wideName.c_str();
	const void* const identifier = m_properties->GetShaderIdentifier(wideNameText);
	std::span<const std::byte> shaderIdentifier = {static_cast<const std::byte*>(identifier), identifier != nullptr ? std::size_t{D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES} : 0};
	return shaderIdentifier;
}
