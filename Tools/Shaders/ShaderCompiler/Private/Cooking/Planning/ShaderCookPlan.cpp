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

static auto GetBindingIdentity(const ShaderParameterDesc* parameter) noexcept
{
	auto bindingIdentity = std::tie(parameter->Name, parameter->Kind);
	return bindingIdentity;
}

// A parameter's position in this catalog-wide order is its descriptor binding in every shader.
static std::vector<const ShaderParameterDesc*> AssignDescriptorBindings(const ShaderContractCatalog& catalog)
{
	std::vector<const ShaderParameterDesc*> assignment;
	for (const ShaderContract& shader : catalog)
	{
		std::ranges::transform(shader.Parameters, std::back_inserter(assignment), [](const ShaderParameterDesc& parameter) { return &parameter; });
	}

	std::ranges::sort(assignment, {}, GetBindingIdentity);
	const auto duplicates = std::ranges::unique(assignment, {}, GetBindingIdentity);
	assignment.erase(duplicates.begin(), duplicates.end());
	return assignment;
}

// Shaders without declared parameters bind through the names that identify one parameter in the whole catalog.
static std::vector<ShaderDescriptorBinding> SelectDescriptorBindings(const ShaderContract& shader, const std::vector<const ShaderParameterDesc*>& assignment)
{
	std::vector<ShaderDescriptorBinding> bindings;
	for (std::uint32_t index = 0; index < assignment.size(); ++index)
	{
		const ShaderParameterDesc* assigned = assignment[index];
		const auto isAssigned = [&](const ShaderParameterDesc& parameter)
		{
			const bool bMatches = GetBindingIdentity(&parameter) == GetBindingIdentity(assigned);
			return bMatches;
		};

		const bool bSelected = shader.Parameters.empty() ? std::ranges::count(assignment, assigned->Name, &ShaderParameterDesc::Name) == 1 : std::ranges::any_of(shader.Parameters, isAssigned);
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
	const bool bHasParameters = shader.ParameterStruct && !shader.ParameterStruct->Values.empty();
	if (bHasParameters)
	{
		source = std::format("cbuffer {}\n{{\n", shader.ParameterStruct->AutoParametersName);
		for (const ShaderParameterValueDesc& value : shader.ParameterStruct->Values)
		{
			const char component = "xyzw"[value.OffsetInBytes % 16u / 4u];
			std::format_to(std::back_inserter(source), "{} {} : packoffset(c{}.{});\n", value.HlslType, value.Name, value.OffsetInBytes / 16u, component);
		}

		source += "};\n";
	}

	const auto writeCompilerInput = source + std::format("#include \"{}\"\n", shader.Registration.SourcePath);
	return writeCompilerInput;
}

static std::vector<const ShaderContract*> SelectShaders(const ShaderCookSettings& settings, const ShaderCookPlan& plan)
{
	std::ranges::for_each(settings.ChangedVirtualPaths, ShaderSourceMounts::ValidateVirtualPath);

	const auto isSelected = [&](const ShaderContract& shader)
	{
		const bool bSelectsFullCatalog = settings.SelectsFullCatalog();
		if (bSelectsFullCatalog)
		{
			return true;
		}

		const bool bShaderIdEmpty = settings.ShaderId.empty();
		if (!bShaderIdEmpty)
		{
			const bool bMatches = shader.Registration.ShaderName == settings.ShaderId;
			return bMatches;
		}

		const auto record = plan.Dependencies.find(shader.Registration.ShaderName);
		const bool bIsMatches = record != plan.Dependencies.end() && std::ranges::find_first_of(record->second, settings.ChangedVirtualPaths) != record->second.end();
		return bIsMatches;
	};

	std::vector<const ShaderContract*> selected;
	for (const ShaderContract& shader : plan.Catalog)
	{
		const bool bIsSelected = isSelected(shader);
		if (bIsSelected)
		{
			selected.push_back(&shader);
		}
	}

	const bool bMissingShader = selected.empty() && !settings.ShaderId.empty();
	if (bMissingShader)
	{
		const std::string message = std::format("Unknown registered shader '{}'.", settings.ShaderId);
		throw Diagnostics::Error(message);
	}

	return selected;
}

static void AppendJobs(const ShaderContract& shader, const ShaderCookSettings& settings, const std::vector<const ShaderParameterDesc*>& assignment, ShaderCookPlan& plan)
{
	const std::vector<ShaderDescriptorBinding> bindings = SelectDescriptorBindings(shader, assignment);
	const std::string compilerInput = WriteCompilerInput(shader);
	for (const ShaderTarget target : settings.Targets)
	{
		plan.Jobs.emplace_back(shader, settings, target, bindings, compilerInput);
	}

	// The compiler reports the files it reached.
	plan.Dependencies.insert_or_assign(std::string(shader.Registration.ShaderName), std::set<std::string>());
}

ShaderCookPlan BuildShaderCookPlan(const ShaderCookSettings& settings)
{
	ShaderCookPlan plan{.Catalog = BuildShaderContractCatalog(), .Toolchain = ReadShaderCompilerToolchain()};
	const bool bSelectsFullCatalog = settings.SelectsFullCatalog();
	if (!bSelectsFullCatalog)
	{
		const auto cookedShaderRootPath = Filesystem::GetCookedShaderRootPath();
		plan.Dependencies = ReadShaderDependencies(cookedShaderRootPath);
	}

	const std::vector<const ShaderParameterDesc*> assignment = AssignDescriptorBindings(plan.Catalog);
	const std::vector<const ShaderContract*> selected = SelectShaders(settings, plan);
	plan.bFullCatalog = selected.size() == plan.Catalog.size();

	for (const ShaderContract* shader : selected)
	{
		AppendJobs(*shader, settings, assignment, plan);
	}

	const auto isRegistered = [&plan](std::string_view name)
	{
		const bool bHasMatch = std::ranges::any_of(
			plan.Catalog,
			[name](const ShaderContract& shader)
			{
				const bool bMatches = shader.Registration.ShaderName == name;
				return bMatches;
			});
		return bHasMatch;
	};

	plan.RemovedShaderCount = std::erase_if(
		plan.Dependencies,
		[&isRegistered](const auto& record)
		{
			const bool bMatches = !isRegistered(record.first);
			return bMatches;
		});

	const bool bDependenciesSizeDiffers = plan.Dependencies.size() != plan.Catalog.size();
	if (bDependenciesSizeDiffers)
	{
		throw Diagnostics::Error("Shader dependency metadata does not cover the registered catalog. Run ShaderCompiler cook to rebuild all shaders.");
	}

	return plan;
}
