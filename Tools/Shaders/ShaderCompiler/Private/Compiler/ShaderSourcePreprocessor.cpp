#include "Compiler/ShaderSourcePreprocessor.h"

#include "Compiler/ShaderSourceMountTable.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Hash/HashUtils.h"

#include <algorithm>
#include <format>
#include <iterator>
#include <ranges>
#include <regex>
#include <utility>

enum class ShaderIncludeState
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
	const std::filesystem::path filePath = ShaderSourceMountTable::WorkspaceMounts().ResolvePhysicalPath(virtualPath);
	std::string text;
	std::string fileError;
	if (!Files::TryReadAllText(filePath, text, fileError) || text.empty())
	{
		throw Diagnostics::Error(std::format("Failed to read shader source '{}' while preprocessing includes.", virtualPath));
	}

	return text;
}

static std::string ResolveIncludePath(std::string_view includerPath, std::string_view includePath)
{
	try
	{
		return ShaderSourceMountTable::WorkspaceMounts().ResolveInclude(includerPath, includePath);
	}
	catch (const Diagnostics::Error& error)
	{
		throw Diagnostics::Error(std::format("Failed to resolve include '{}' referenced from '{}': {}", includePath, includerPath, error.what()));
	}
}

static std::string MakeLinePath(std::string_view path)
{
	std::string linePath(path);
	for (std::size_t index = 0; index < linePath.size(); ++index)
	{
		if (linePath[index] == '"')
		{
			linePath.insert(index, 1u, '\\');
			++index;
		}
	}
	return linePath;
}

static void AppendLineDirective(std::string& outSource, std::uint32_t lineNumber, std::string_view linePath)
{
	std::format_to(std::back_inserter(outSource), "#line {} \"{}\"\n", lineNumber, linePath);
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

	const std::string linePath = MakeLinePath(pathKey);
	AppendLineDirective(outSource, 1u, linePath);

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
			AppendLineDirective(outSource, lineNumber + 1u, linePath);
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

static bool IsShaderIdentifier(std::string_view name)
{
	const auto isLetter = [](unsigned char value)
	{
		return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') || value == '_';
	};
	if (name.empty() || !isLetter(name.front()))
	{
		return false;
	}
	return std::ranges::all_of(name, [&isLetter](unsigned char value) { return isLetter(value) || (value >= '0' && value <= '9'); });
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

static PreparedShaderSource DescribeSource(std::string text, const ShaderPreprocessContext& context)
{
	const auto contentHash = Hash::Fnv1a64(text);
	PreparedShaderSource source{.Text = std::move(text), .ContentHash = contentHash};
	source.VirtualDependencies.reserve(context.Dependencies.size());
	std::string canonical;
	canonical.reserve(context.Dependencies.size() * 64);
	for (const auto& path : context.Dependencies | std::views::keys)
	{
		const auto hash = Hash::Fnv1a64(context.Files.find(path)->second);
		canonical += std::to_string(path.size());
		canonical += ':';
		canonical += path;
		canonical += ';';
		canonical += std::to_string(hash == 0 ? Hash::kFnv64OffsetBasis : hash);
		canonical += ';';
		source.VirtualDependencies.emplace_back(path);
	}
	const auto closureHash = Hash::Fnv1a64(canonical);
	source.DependencyClosureHash = closureHash == 0 ? Hash::kFnv64OffsetBasis : closureHash;
	return source;
}

const PreparedShaderSource& ShaderSourceSnapshot::Prepare(const ShaderCompileRequest& request)
{
	if (!IsShaderIdentifier(request.Shader.Registration.EntryPoint))
	{
		throw Diagnostics::Error("Shader entry point must be an ASCII identifier.");
	}

	std::string sourceText;
	if (request.Shader.parameterStruct && !request.Shader.parameterStruct->Values.empty())
	{
		const auto& descriptor = *request.Shader.parameterStruct;
		sourceText += "cbuffer " + descriptor.AutoParametersName + "\n{\n";
		for (const auto& value : descriptor.Values)
		{
			sourceText += value.HlslType + " " + value.Name + " : packoffset(c" + std::to_string(value.OffsetInBytes / 16u) + "." + "xyzw"[value.OffsetInBytes % 16u / 4u] + ");\n";
		}
		sourceText += "};\n";
	}
	ShaderPreprocessContext context{.Files = m_files};
	VisitFile(request.VirtualSourcePath, context, sourceText);
	return m_preparedSources.emplace_back(DescribeSource(std::move(sourceText), context));
}
