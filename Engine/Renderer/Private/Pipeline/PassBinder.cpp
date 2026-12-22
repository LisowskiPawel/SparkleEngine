#include "../PCH.h"
#include "Pipeline/PassBinder.h"

#include "RHI/Public/Commands/RenderCommandList.h"
#include "FrameGraph/Execution/FrameGraphResourceCommands.h"
#include "ShaderParameters/PassParameterSet.h"

#include <string>
#include <string_view>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_passBinderLogger, "Renderer.PassBinder");

struct BindingRequest;

static void BindCompiledPassParameter(const BindingRequest& request);
static void BindConstantBuffer(const BindingRequest& request);
static void BindAccelerationStructure(const BindingRequest& request);
static void BindResourceTable(const BindingRequest& request, bool bReadWrite);
static void BindPushConstantData(const BindingRequest& request);
static void BindDescriptorTable(RenderCommandList& commandList, const CompiledBinding& compiledBinding, RhiGpuDescriptorHandle descriptorTable, ERhiBindPoint domain);
static void BindDescriptorTable(RenderCommandList& commandList, const CompiledBinding& compiledBinding, RhiDescriptorTableBinding descriptorTable, ERhiBindPoint domain);
static void BindPushConstants(RenderCommandList& commandList, const CompiledBinding& compiledBinding, const void* data, std::uint32_t constantCount, ERhiBindPoint domain);
static void Require(bool bCondition, std::string_view message);

struct BindingRequest final
{
	RenderCommandList& CommandList;
	const FrameGraphResourceCommands& Resources;
	const CompiledBinding& Binding;
	const PassParameterBinding* Parameters;
	ERhiBindPoint BindPoint = ERhiBindPoint::Graphics;
};

void BindPassParameters(RenderCommandList& commandList, const FrameGraphResourceCommands& resources, const RenderBindingLayout& layout, const PassParameterSet& parameterSet, ERhiBindPoint domain)
{
	// Raster permutations consume a subset of the shared draw parameters.
	if (domain != ERhiBindPoint::Graphics)
	{
		Require(layout.GetParameterLayout().MatchesDynamicParameters(parameterSet.GetLayout()), "Pass parameter layout does not match the compiled binding layout.");
	}

	commandList.SetBindingLayout(domain, layout);
	for (const CompiledBinding& binding : layout.GetBindings())
	{
		if (binding.Type == CompiledBindingType::ImmutableSampler)
		{
			continue;
		}
		BindCompiledPassParameter(
		    BindingRequest{
		        .CommandList = commandList,
		        .Resources = resources,
		        .Binding = binding,
		        .Parameters = parameterSet.FindBinding(binding.Name),
		        .BindPoint = domain});
	}
}

static void BindCompiledPassParameter(const BindingRequest& request)
{
	switch (request.Binding.Type)
	{
		case CompiledBindingType::ConstantBuffer:
			BindConstantBuffer(request);
			return;
		case CompiledBindingType::AccelerationStructure:
			BindAccelerationStructure(request);
			return;
		case CompiledBindingType::ReadOnlyResourceTable:
			BindResourceTable(request, false);
			return;
		case CompiledBindingType::ReadWriteResourceTable:
			BindResourceTable(request, true);
			return;
		case CompiledBindingType::ImmutableSampler:
			return;
		case CompiledBindingType::PushConstants:
			BindPushConstantData(request);
			return;
		default:
			Diagnostics::Fatal(g_passBinderLogger, __FILE__, __LINE__, "Compiled pass binding has an unsupported type.");
	}
}

static void BindConstantBuffer(const BindingRequest& request)
{
	Require(request.Parameters != nullptr, "Constant-buffer binding is absent from the pass parameter set.");
	const PassParameterUniformBindingData* uniformData = request.Parameters->AsUniformData();
	Require(uniformData != nullptr, "Constant-buffer binding has incompatible parameter data.");

	const bool bBound = request.CommandList.BindConstantBuffer(request.BindPoint, request.Binding.BindingIndex, uniformData->Data, uniformData->SizeInBytes);
	Require(bBound, "Could not upload and bind pass constant data.");
}

static void BindAccelerationStructure(const BindingRequest& request)
{
	Require(request.Parameters != nullptr, "Acceleration-structure binding is absent from the pass parameter set.");
	const FrameGraphAccelerationStructureHandle* accelerationStructure = request.Parameters->AsAccelerationStructureHandle();
	Require(accelerationStructure != nullptr, "Acceleration-structure binding has incompatible parameter data.");
	const RhiResourceHandle resource = request.Resources.ResolveAccelerationStructure(*accelerationStructure);
	Require(static_cast<bool>(resource), "Acceleration-structure binding resolved to no resource.");
	request.CommandList.BindAccelerationStructure(request.BindPoint, request.Binding.BindingIndex, resource);
}

static void BindResourceTable(const BindingRequest& request, bool bReadWrite)
{
	Require(request.Parameters != nullptr, bReadWrite ? "Read-write resource binding is absent from the pass parameter set." : "Read-only resource binding is absent from the pass parameter set.");
	if (const PassParameterDescriptorTableBindingData* descriptorTableData = request.Parameters->AsDescriptorTableData())
	{
		if (descriptorTableData->Table)
		{
			BindDescriptorTable(request.CommandList, request.Binding, descriptorTableData->Table, request.BindPoint);
		}
		else
		{
			BindDescriptorTable(request.CommandList, request.Binding, descriptorTableData->GpuHandle, request.BindPoint);
		}
		return;
	}

	const FrameGraphResourceHandle* resource = request.Parameters->AsResource();
	Require(resource != nullptr, bReadWrite ? "Read-write resource binding has incompatible parameter data." : "Read-only resource binding has incompatible parameter data.");
	const RhiGpuDescriptorHandle view = bReadWrite ? request.Resources.ResolveUnorderedAccessView(*resource) : request.Resources.ResolveShaderResourceView(*resource);
	BindDescriptorTable(request.CommandList, request.Binding, view, request.BindPoint);
}

static void BindPushConstantData(const BindingRequest& request)
{
	Require(request.Parameters != nullptr, "Push-constant binding is absent from the pass parameter set.");
	const PassParameterUniformBindingData* uniformData = request.Parameters->AsUniformData();
	Require(uniformData != nullptr, "Push-constant binding has incompatible parameter data.");
	BindPushConstants(request.CommandList, request.Binding, uniformData->Data, uniformData->SizeInBytes / static_cast<std::uint32_t>(sizeof(std::uint32_t)), request.BindPoint);
}

static void Require(bool bCondition, std::string_view message)
{
	if (!bCondition)
	{
		Diagnostics::Fatal(g_passBinderLogger, __FILE__, __LINE__, message);
	}
}

static void BindDescriptorTable(RenderCommandList& commandList, const CompiledBinding& compiledBinding, RhiGpuDescriptorHandle descriptorTable, ERhiBindPoint domain)
{
	Require(static_cast<bool>(descriptorTable), "Pass resource binding resolved to a null GPU descriptor handle.");
	commandList.BindDescriptorTable(domain, compiledBinding.BindingIndex, descriptorTable);
}

static void BindDescriptorTable(RenderCommandList& commandList, const CompiledBinding& compiledBinding, RhiDescriptorTableBinding descriptorTable, ERhiBindPoint domain)
{
	Require(static_cast<bool>(descriptorTable), "Pass resource binding resolved to an invalid logical descriptor table.");
	commandList.BindDescriptorTable(domain, compiledBinding.BindingIndex, descriptorTable);
}

static void BindPushConstants(RenderCommandList& commandList, const CompiledBinding& compiledBinding, const void* data, std::uint32_t constantCount, ERhiBindPoint domain)
{
	Require(data != nullptr, "Push-constant binding has no data.");
	Require(constantCount > 0, "Push-constant binding has no values.");

	commandList.SetPushConstants(domain, compiledBinding.BindingIndex, constantCount, data, 0);
}
