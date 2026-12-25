// Decides what one cook compiles: the selected shaders, their targets and the bindings they must agree on.

#include "Cooking/Planning/ShaderCookPlan.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Compiler/ShaderSourceMounts.h"
#include "Cooking/ShaderCookSettings.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <format>
#include <iterator>
#include <tuple>

namespace ShaderCookPlanning
{
	static auto GetBindingIdentity(const ShaderParameterDesc* parameter) noexcept
	{
		return std::tie(parameter->Name, parameter->Kind, parameter->ResourceDomain, parameter->Access);
	}

	// A parameter's position in this catalog-wide order is its descriptor binding in every shader.
	static std::vector<const ShaderParameterDesc*> AssignDescriptorBindings(const ShaderContractCatalog& catalog)
	{
		std::vector<const ShaderParameterDesc*> assignment;
		for (const ShaderContract& shader : catalog)
		{
			std::ranges::transform(shader.parameterLayout.GetParameters(), std::back_inserter(assignment), [](const ShaderParameterDesc& parameter) { return &parameter; });
		}
		std::ranges::sort(assignment, {}, GetBindingIdentity);
		const auto duplicates = std::ranges::unique(assignment, {}, GetBindingIdentity);
		assignment.erase(duplicates.begin(), duplicates.end());
		return assignment;
	}

	// Shaders without declared parameters bind through the names that identify one parameter in the whole catalog.
	static std::vector<ShaderDescriptorBinding> SelectDescriptorBindings(const ShaderContract& shader, const std::vector<const ShaderParameterDesc*>& assignment)
	{
		const std::vector<ShaderParameterDesc>& parameters = shader.parameterLayout.GetParameters();
		std::vector<ShaderDescriptorBinding> bindings;
		for (std::uint32_t index = 0; index < assignment.size(); ++index)
		{
			const ShaderParameterDesc* assigned = assignment[index];
			const auto isAssigned = [&](const ShaderParameterDesc& parameter)
			{
				return GetBindingIdentity(&parameter) == GetBindingIdentity(assigned);
			};
			const bool bSelected = parameters.empty() ? std::ranges::count(assignment, assigned->Name, &ShaderParameterDesc::Name) == 1 : std::ranges::any_of(parameters, isAssigned);
			if (bSelected)
			{
				bindings.emplace_back(assigned->Name, index);
			}
		}
		return bindings;
	}

	// Automatic parameters are declared from the C++ layout, so shader source never repeats their offsets.
	static std::string WriteCompilerInput(const ShaderContract& shader)
	{
		std::string source;
		if (shader.parameterStruct && !shader.parameterStruct->Values.empty())
		{
			source = std::format("cbuffer {}\n{{\n", shader.parameterStruct->AutoParametersName);
			for (const ShaderParameterValueDesc& value : shader.parameterStruct->Values)
			{
				const char component = "xyzw"[value.OffsetInBytes % 16u / 4u];
				std::format_to(std::back_inserter(source), "{} {} : packoffset(c{}.{});\n", value.HlslType, value.Name, value.OffsetInBytes / 16u, component);
			}
			source += "};\n";
		}
		return source + std::format("#include \"{}\"\n", shader.Registration.SourcePath);
	}

	static std::vector<const ShaderContract*> SelectShaders(const ShaderCookSettings& settings, const ShaderCookPlan& plan)
	{
		std::ranges::for_each(settings.changedVirtualPaths, ShaderSourceMounts::ValidateVirtualPath);
		const auto isSelected = [&](const ShaderContract& shader)
		{
			if (settings.SelectsFullCatalog())
			{
				return true;
			}
			if (!settings.shaderId.empty())
			{
				return shader.Registration.ShaderName == settings.shaderId;
			}
			const auto record = plan.dependencies.find(shader.Registration.ShaderName);
			return record != plan.dependencies.end() && std::ranges::find_first_of(record->second, settings.changedVirtualPaths) != record->second.end();
		};
		std::vector<const ShaderContract*> selected;
		for (const ShaderContract& shader : plan.catalog)
		{
			if (isSelected(shader))
			{
				selected.push_back(&shader);
			}
		}
		if (selected.empty() && !settings.shaderId.empty())
		{
			throw Diagnostics::Error(std::format("Unknown registered shader '{}'.", settings.shaderId));
		}
		return selected;
	}

	static void AppendJobs(const ShaderContract& shader, const ShaderCookSettings& settings, const std::vector<const ShaderParameterDesc*>& assignment, ShaderCookPlan& plan)
	{
		const std::vector<ShaderDescriptorBinding> bindings = SelectDescriptorBindings(shader, assignment);
		const std::string compilerInput = WriteCompilerInput(shader);
		for (const ShaderTarget target : settings.targets)
		{
			plan.jobs.emplace_back(shader, settings, target, bindings, compilerInput);
		}
		// The compiler reports the files it reached.
		plan.dependencies.insert_or_assign(std::string(shader.Registration.ShaderName), std::set<std::string>());
	}
}

using namespace ShaderCookPlanning;

ShaderCookPlan BuildShaderCookPlan(const ShaderCookSettings& settings)
{
	ShaderCookPlan plan{.catalog = BuildShaderContractCatalog(), .toolchain = ReadShaderCompilerToolchain()};
	if (!settings.SelectsFullCatalog())
	{
		plan.dependencies = ReadShaderDependencies(Filesystem::GetCookedShaderRootPath());
	}
	const std::vector<const ShaderParameterDesc*> assignment = AssignDescriptorBindings(plan.catalog);
	const std::vector<const ShaderContract*> selected = SelectShaders(settings, plan);
	plan.bFullCatalog = selected.size() == plan.catalog.size();
	for (const ShaderContract* shader : selected)
	{
		AppendJobs(*shader, settings, assignment, plan);
	}

	const auto isRegistered = [&plan](std::string_view name)
	{
		return std::ranges::any_of(plan.catalog, [name](const ShaderContract& shader) { return shader.Registration.ShaderName == name; });
	};
	plan.removedShaderCount = std::erase_if(plan.dependencies, [&isRegistered](const auto& record) { return !isRegistered(record.first); });
	if (plan.dependencies.size() != plan.catalog.size())
	{
		throw Diagnostics::Error("Shader dependency metadata does not cover the registered catalog. Run ShaderCompiler cook to rebuild all shaders.");
	}
	return plan;
}
