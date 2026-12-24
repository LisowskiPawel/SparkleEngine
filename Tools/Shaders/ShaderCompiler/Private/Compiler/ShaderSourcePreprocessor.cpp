#include "Compiler/ShaderSourcePreprocessor.h"

#include "Compiler/ShaderSourceMounts.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"

#include <format>
#include <iterator>
#include <ranges>
#include <regex>
#include <utility>

enum class ShaderIncludeState : std::uint8_t
{
	Available,
	Active,
	Once
};

struct ShaderPreprocessContext final
{
	std::map<std::string, std::string, std::less<>>& Files;
	std::map<std::string_view, ShaderIncludeState> Dependencies;
};

// The same directive matches in a complete source file and in an individual line.
static const std::regex kPragmaOnce(R"((?:^|\n)[^\S\n]*#[^\S\n]*pragma[^\S\n]+once\b)", std::regex::icase);

static std::string ReadSourceText(std::string_view virtualPath)
{
	auto text = Files::ReadFileText(ShaderSourceMounts::ResolvePhysicalPath(virtualPath));
	if (text.empty())
	{
		throw Diagnostics::Error(std::format("Shader source '{}' is empty.", virtualPath));
	}
	return text;
}

static std::string ResolveIncludePath(std::string_view includerPath, std::string_view includePath)
{
	try
	{
		return ShaderSourceMounts::ResolveInclude(includerPath, includePath);
	}
	catch (const Diagnostics::Error& error)
	{
		throw Diagnostics::Error(std::format("Failed to resolve include '{}' referenced from '{}': {}", includePath, includerPath, error.what()));
	}
}

static void AppendLineDirective(std::string& outSource, std::uint32_t lineNumber, std::string_view path)
{
	std::format_to(std::back_inserter(outSource), "#line {} \"{}\"\n", lineNumber, path);
}

static void VisitFile(std::string filePath, ShaderPreprocessContext& context, std::string& outSource)
{
	const auto [source, bInserted] = context.Files.try_emplace(std::move(filePath));
	auto& [pathKey, sourceText] = *source;
	if (bInserted)
	{
		sourceText = ReadSourceText(pathKey);
	}
	const auto [dependency, bFirstVisit] = context.Dependencies.try_emplace(pathKey, ShaderIncludeState::Available);
	auto& state = dependency->second;
	if (state == ShaderIncludeState::Once)
	{
		return;
	}
	if (state == ShaderIncludeState::Active)
	{
		throw Diagnostics::Error(std::format("Detected recursive shader include while preprocessing '{}'", pathKey));
	}
	const bool bIncludeOnce = bFirstVisit && std::regex_search(sourceText, kPragmaOnce);
	state = bIncludeOnce ? ShaderIncludeState::Once : ShaderIncludeState::Active;

	AppendLineDirective(outSource, 1u, pathKey);

	static const std::regex includeRegex(R"(^\s*#\s*include\s*["<]([^">]+)[">])", std::regex::icase);

	const std::string_view text(sourceText);
	std::cmatch match;
	std::uint32_t lineNumber = 0;
	for (const auto raw : text | std::views::split('\n'))
	{
		if (raw.begin() == text.end())
		{
			break;
		}
		++lineNumber;
		const std::string_view line(raw.begin(), raw.end());
		if (std::regex_search(line.data(), line.data() + line.size(), match, includeRegex))
		{
			const std::string_view include(match[1].first, match[1].second);
			VisitFile(ResolveIncludePath(pathKey, include), context, outSource);
			AppendLineDirective(outSource, lineNumber + 1u, pathKey);
		}
		else
		{
			if (!std::regex_search(line.data(), line.data() + line.size(), kPragmaOnce))
			{
				outSource += line;
			}
			outSource += '\n';
		}
	}

	if (!bIncludeOnce)
	{
		state = ShaderIncludeState::Available;
	}
}

void ShaderSourceSnapshot::VerifyCurrent() const
{
	for (const auto& [path, contents] : m_files)
	{
		if (ReadSourceText(path) != contents)
		{
			throw Diagnostics::Error(std::format("Shader source '{}' changed during the cook.", path));
		}
	}
}

// Automatic parameters are declared from the C++ layout, so shader source never repeats their offsets.
static std::string DeclareAutomaticParameters(const ShaderParameterStructDescriptor& descriptor)
{
	std::string text = std::format("cbuffer {}\n{{\n", descriptor.AutoParametersName);
	for (const auto& value : descriptor.Values)
	{
		const char component = "xyzw"[value.OffsetInBytes % 16u / 4u];
		std::format_to(std::back_inserter(text), "{} {} : packoffset(c{}.{});\n", value.HlslType, value.Name, value.OffsetInBytes / 16u, component);
	}
	return text + "};\n";
}

const PreparedShaderSource& ShaderSourceSnapshot::Prepare(const ShaderContract& shader)
{
	PreparedShaderSource& source = m_preparedSources.emplace_back();
	if (shader.parameterStruct && !shader.parameterStruct->Values.empty())
	{
		source.Text = DeclareAutomaticParameters(*shader.parameterStruct);
	}
	ShaderPreprocessContext context{.Files = m_files};
	VisitFile(std::string(shader.Registration.SourcePath), context, source.Text);
	const auto dependencies = context.Dependencies | std::views::keys;
	source.VirtualDependencies.assign(dependencies.begin(), dependencies.end());
	return source;
}
