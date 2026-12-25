#include "PCH.h"
#include "FrameGraph/Pipeline/PassBinder.h"

#include "RHI/Public/Commands/RhiCommandList.h"
#include "FrameGraph/Execution/FrameGraphPassResources.h"
#include "FrameGraph/ShaderParameters/PassParameterSet.h"

#include <format>
#include <string_view>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_passBinderLogger, "Renderer.PassBinder");

static void Require(bool bCondition, std::string_view message)
{
	if (!bCondition)
	{
		Diagnostics::Fatal(g_passBinderLogger, __FILE__, __LINE__, message);
	}
}

static void BindResourceTable(RhiCommandList& commandList, const FrameGraphPassResources& resources, const RhiBindingLayoutItem& binding, const PassParameterBinding& parameter, RhiBindPoint domain)
{
	if (const auto* descriptors = std::get_if<PassParameterDescriptorTableBindingData>(&parameter))
	{
		if (descriptors->Table)
		{
			commandList.BindDescriptorTable(domain, binding.BindingIndex, descriptors->Table);
		}
		else
		{
			commandList.BindDescriptorTable(domain, binding.BindingIndex, descriptors->GpuHandle);
		}
		return;
	}

	const auto* resource = std::get_if<FrameGraphResourceHandle>(&parameter);
	Require(resource != nullptr, "Pass resource binding has incompatible parameter data.");
	const bool bReadWrite = binding.Type == RhiBindingType::ReadWriteResourceTable;
	const auto view = bReadWrite ? resources.ResolveUnorderedAccessView(*resource) : resources.ResolveShaderResourceView(*resource);
	Require(static_cast<bool>(view), "Pass resource binding resolved to a null GPU descriptor handle.");
	commandList.BindDescriptorTable(domain, binding.BindingIndex, view);
}

static void BindUniformData(RhiCommandList& commandList, const RhiBindingLayoutItem& binding, const PassParameterBinding& parameter, RhiBindPoint domain)
{
	const auto* uniform = std::get_if<PassParameterUniformBindingData>(&parameter);
	Require(uniform != nullptr, "Uniform binding has incompatible parameter data.");
	const bool bBound = commandList.BindConstantBuffer(domain, binding.BindingIndex, uniform->Data, uniform->SizeInBytes);
	Require(bBound, "Could not upload and bind pass constant data.");
}

static void BindCompiledPassParameter(
	RhiCommandList& commandList,
	const FrameGraphPassResources& resources,
	const RhiBindingLayoutItem& binding,
	const PassParameterBinding& parameter,
	RhiBindPoint domain)
{
	switch (binding.Type)
	{
		case RhiBindingType::ConstantBuffer:
			BindUniformData(commandList, binding, parameter, domain);
			return;
		case RhiBindingType::AccelerationStructure:
		{
			const auto* handle = std::get_if<FrameGraphResourceHandle>(&parameter);
			Require(handle != nullptr, "Acceleration-structure binding has incompatible parameter data.");
			const auto resource = resources.ResolveAccelerationStructure(*handle);
			Require(static_cast<bool>(resource), "Acceleration-structure binding resolved to no resource.");
			commandList.BindAccelerationStructure(domain, binding.BindingIndex, resource);
			return;
		}
		case RhiBindingType::ReadOnlyResourceTable:
		case RhiBindingType::ReadWriteResourceTable:
			BindResourceTable(commandList, resources, binding, parameter, domain);
			return;
		default:
			Diagnostics::Fatal(g_passBinderLogger, __FILE__, __LINE__, "Compiled pass binding has an unsupported type.");
	}
}

void BindPassParameters(RhiCommandList& commandList, const FrameGraphPassResources& resources, const RhiBindingLayout& layout, const PassParameterSet& parameterSet, RhiBindPoint domain)
{
	// Raster permutations consume a subset of the shared draw parameters.
	if (domain != RhiBindPoint::Graphics)
	{
		Require(layout.GetParameterLayout().MatchesDynamicParameters(parameterSet.GetLayout()), "Pass parameter layout does not match the compiled binding layout.");
	}

	commandList.SetBindingLayout(domain, layout);
	for (const RhiBindingLayoutItem& binding : layout.GetBindings())
	{
		if (binding.Type == RhiBindingType::ImmutableSampler)
		{
			continue;
		}
		const auto* parameter = parameterSet.FindBinding(binding.Name);
		if (!parameter)
		{
			const auto message = std::format("Compiled pass binding '{}' is absent from the pass parameter set.", binding.Name);
			Diagnostics::Fatal(g_passBinderLogger, __FILE__, __LINE__, message);
		}
		if (std::holds_alternative<std::monostate>(*parameter))
		{
			parameterSet.ReportMissingBindings();
		}
		BindCompiledPassParameter(commandList, resources, binding, *parameter, domain);
	}
}
