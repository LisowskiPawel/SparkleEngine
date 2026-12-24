#include "../PCH.h"
#include "Pipeline/PassBinder.h"

#include "RHI/Public/Commands/RenderCommandList.h"
#include "FrameGraph/Execution/FrameGraphResourceCommands.h"
#include "ShaderParameters/PassParameterSet.h"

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

static void BindResourceTable(RenderCommandList& commandList, const FrameGraphResourceCommands& resources, const CompiledBinding& binding, const PassParameterBinding& parameter, ERhiBindPoint domain)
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
	const bool bReadWrite = binding.Type == CompiledBindingType::ReadWriteResourceTable;
	const auto view = bReadWrite ? resources.ResolveUnorderedAccessView(*resource) : resources.ResolveShaderResourceView(*resource);
	Require(static_cast<bool>(view), "Pass resource binding resolved to a null GPU descriptor handle.");
	commandList.BindDescriptorTable(domain, binding.BindingIndex, view);
}

static void BindUniformData(RenderCommandList& commandList, const CompiledBinding& binding, const PassParameterBinding& parameter, ERhiBindPoint domain)
{
	const auto* uniform = std::get_if<PassParameterUniformBindingData>(&parameter);
	Require(uniform != nullptr, "Uniform binding has incompatible parameter data.");
	if (binding.Type == CompiledBindingType::PushConstants)
	{
		const auto constantCount = uniform->SizeInBytes / static_cast<std::uint32_t>(sizeof(std::uint32_t));
		Require(constantCount > 0, "Push-constant binding has no values.");
		commandList.SetPushConstants(domain, binding.BindingIndex, constantCount, uniform->Data, 0);
		return;
	}
	const bool bBound = commandList.BindConstantBuffer(domain, binding.BindingIndex, uniform->Data, uniform->SizeInBytes);
	Require(bBound, "Could not upload and bind pass constant data.");
}

static void BindCompiledPassParameter(
    RenderCommandList& commandList,
    const FrameGraphResourceCommands& resources,
    const CompiledBinding& binding,
    const PassParameterBinding& parameter,
    ERhiBindPoint domain)
{
	switch (binding.Type)
	{
		case CompiledBindingType::ConstantBuffer:
		case CompiledBindingType::PushConstants:
			BindUniformData(commandList, binding, parameter, domain);
			return;
		case CompiledBindingType::AccelerationStructure:
		{
			const auto* handle = std::get_if<FrameGraphResourceHandle>(&parameter);
			Require(handle != nullptr, "Acceleration-structure binding has incompatible parameter data.");
			const auto resource = resources.ResolveAccelerationStructure(*handle);
			Require(static_cast<bool>(resource), "Acceleration-structure binding resolved to no resource.");
			commandList.BindAccelerationStructure(domain, binding.BindingIndex, resource);
			return;
		}
		case CompiledBindingType::ReadOnlyResourceTable:
		case CompiledBindingType::ReadWriteResourceTable:
			BindResourceTable(commandList, resources, binding, parameter, domain);
			return;
		default:
			Diagnostics::Fatal(g_passBinderLogger, __FILE__, __LINE__, "Compiled pass binding has an unsupported type.");
	}
}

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
