#include "Cooking/Planning/ShaderCookPlan.h"

#include "Assets/Public/Cooked/CookedAssetPaths.h"
#include "Compiler/ShaderSourceMounts.h"
#include "Compiler/ShaderSourceSnapshot.h"
#include "Cooking/Compilation/Dxc/DxcArguments.h"
#include "Cooking/ShaderCookSettings.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Hash/FnvHash.h"

#include <algorithm>
#include <format>
#include <iterator>
#include <tuple>

namespace ShaderCookPlanning
{
	static auto GetBindingIdentity(const PassParameterDesc* parameter) noexcept
	{
		return std::tie(parameter->Name, parameter->Kind, parameter->ResourceDomain, parameter->Access);
	}

	// A parameter's position in this catalog-wide order is its descriptor binding in every shader.
	static std::vector<const PassParameterDesc*> AssignDescriptorBindings(const ShaderContractCatalog& catalog)
	{
		std::vector<const PassParameterDesc*> assignment;
		for (const ShaderContract& shader : catalog)
		{
			std::ranges::transform(shader.parameterLayout.GetParameters(), std::back_inserter(assignment), [](const PassParameterDesc& parameter) { return &parameter; });
		}
		std::ranges::sort(assignment, {}, GetBindingIdentity);
		const auto duplicates = std::ranges::unique(assignment, {}, GetBindingIdentity);
		assignment.erase(duplicates.begin(), duplicates.end());
		return assignment;
	}

	// Shaders without declared parameters bind through the names that identify one parameter in the whole catalog.
	static std::vector<ShaderDescriptorBinding> SelectDescriptorBindings(const ShaderContract& shader, const std::vector<const PassParameterDesc*>& assignment)
	{
		const auto& parameters = shader.parameterLayout.GetParameters();
		std::vector<ShaderDescriptorBinding> bindings;
		for (std::uint32_t index = 0; index < assignment.size(); ++index)
		{
			const PassParameterDesc* assigned = assignment[index];
			const auto isAssigned = [&](const PassParameterDesc& parameter)
			{
				return GetBindingIdentity(&parameter) == GetBindingIdentity(assigned);
			};
			const bool bSelected = parameters.empty() ? std::ranges::count(assignment, assigned->Name, &PassParameterDesc::Name) == 1 : std::ranges::any_of(parameters, isAssigned);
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
			for (const auto& value : shader.parameterStruct->Values)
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

	static void AppendJobs(const ShaderContract& shader, const ShaderCookSettings& settings, const std::vector<const PassParameterDesc*>& assignment, ShaderCookPlan& plan)
	{
		const auto bindings = SelectDescriptorBindings(shader, assignment);
		for (const ShaderTarget target : settings.targets)
		{
			plan.jobs.emplace_back(shader, settings, target, bindings, WriteCompilerInput(shader));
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
	const auto assignment = AssignDescriptorBindings(plan.catalog);
	const auto selected = SelectShaders(settings, plan);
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

std::uint64_t HashShaderInputs(const ShaderCompileJob& job, const ShaderCompileResult& result, ShaderSourceSnapshot& sources, std::uint64_t compilerVersion)
{
	std::string identity = std::format("{};", compilerVersion);
	const auto append = [&identity](std::string_view value)
	{
		std::format_to(std::back_inserter(identity), "{}:{};", value.size(), value);
	};

	const auto dxcArguments = BuildDxcArguments(job);
	std::ranges::for_each(dxcArguments, append);
	if (IsSpirVTarget(job.Target))
	{
		for (const auto& binding : job.DescriptorBindings)
		{
			append(std::format("{}={}", binding.Name, binding.Binding));
		}
	}
	append(job.Source);
	for (const auto& path : result.Dependencies)
	{
		append(path);
		append(sources.Read(path));
	}
	return Hash::Fnv1a64(identity);
}
