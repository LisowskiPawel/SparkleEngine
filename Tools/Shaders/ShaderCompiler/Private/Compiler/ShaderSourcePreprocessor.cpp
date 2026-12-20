#include "Compiler/ShaderSourcePreprocessor.h"

#include "Compiler/ShaderSourceMountTable.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Hash/HashUtils.h"

#include <format>
#include <algorithm>
#include <regex>
#include <sstream>
#include <unordered_set>
#include <utility>

static std::string ReadSourceText(std::string_view path);
static std::string ResolveIncludePath(std::string_view includerPath, std::string_view includePath);
static bool ContainsPragmaOnce(std::string_view sourceText);
static std::string MakeLinePath(std::string_view path);
static void AppendLineDirective(std::string& outSource, std::uint32_t lineNumber, std::string_view linePath);

struct ShaderPreprocessContext final
{
	std::map<std::string, std::string>& Files;
	std::map<std::string_view, std::string_view> Dependencies;
	std::unordered_set<std::string_view> OncePathKeys;
	std::unordered_set<std::string_view> ActivePathKeys;
};

static void VisitFile(std::string filePath, ShaderPreprocessContext& context, std::string& outSource)
{
	const auto [source, bInserted] = context.Files.try_emplace(std::move(filePath));
	auto& [pathKey, sourceText] = *source;
	if (bInserted)
	{
		sourceText = ReadSourceText(pathKey);
	}
	context.Dependencies.try_emplace(pathKey, sourceText);

	if (ContainsPragmaOnce(sourceText) && !context.OncePathKeys.insert(pathKey).second)
	{
		return;
	}

	if (!context.ActivePathKeys.insert(pathKey).second)
	{
		throw Diagnostics::Error(std::format("Detected recursive shader include while preprocessing '{}'", pathKey));
	}

	const std::string linePath = MakeLinePath(pathKey);
	AppendLineDirective(outSource, 1u, linePath);

	static const std::regex includeRegex(R"(^\s*#\s*include\s*["<]([^">]+)[">])", std::regex::icase);
	static const std::regex pragmaOnceRegex(R"(^\s*#\s*pragma\s+once\b)", std::regex::icase);

	std::istringstream stream(sourceText);
	std::string line;
	std::smatch match;
	std::uint32_t lineNumber = 1;
	while (std::getline(stream, line))
	{
		if (std::regex_search(line, pragmaOnceRegex))
		{
			outSource += '\n';
			++lineNumber;
			continue;
		}

		if (std::regex_search(line, match, includeRegex))
		{
			const std::string includeSpec = match[1].str();
			VisitFile(ResolveIncludePath(pathKey, includeSpec), context, outSource);
			AppendLineDirective(outSource, lineNumber + 1u, linePath);
		}
		else
		{
			outSource += line;
			outSource += '\n';
		}

		++lineNumber;
	}

	context.ActivePathKeys.erase(pathKey);
}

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

static bool ContainsPragmaOnce(std::string_view sourceText)
{
	static const std::regex pragmaOnceRegex(R"(^\s*#\s*pragma\s+once\b)", std::regex::icase);
	std::istringstream stream(std::string{sourceText});
	std::string line;
	while (std::getline(stream, line))
	{
		if (std::regex_search(line, pragmaOnceRegex))
		{
			return true;
		}
	}
	return false;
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
	outSource += "#line ";
	outSource += std::to_string(lineNumber);
	outSource += " \"";
	outSource += linePath;
	outSource += "\"\n";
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
	for (const auto& [path, contents] : context.Dependencies)
	{
		const auto hash = Hash::Fnv1a64(contents);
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
	if (!IsShaderIdentifier(request.EntryPoint))
	{
		throw Diagnostics::Error("Shader entry point must be an ASCII identifier.");
	}

	std::string sourceText;
	if (request.ParameterStruct && !request.ParameterStruct->Values.empty())
	{
		const auto& descriptor = *request.ParameterStruct;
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
