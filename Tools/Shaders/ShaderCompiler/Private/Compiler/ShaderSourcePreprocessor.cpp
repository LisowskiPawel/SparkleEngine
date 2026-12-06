#include "PCH.h"

#include "Compiler/ShaderSourcePreprocessor.h"

#include "Compiler/ShaderSourceMountTable.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Hash/HashUtils.h"

#include <format>
#include <algorithm>
#include <map>
#include <regex>
#include <sstream>
#include <unordered_set>
#include <utility>

struct ShaderPreprocessContext;

static const std::string& ReadSourceFile(const std::string& path, const ShaderCompileRequest& request, ShaderPreprocessContext& context);
static std::string ReadSourceText(std::string_view virtualPath, const ShaderCompileRequest& request);
static std::string ResolveIncludePath(std::string_view includerPath, std::string_view includePath, const ShaderCompileRequest& request);
static bool ContainsPragmaOnce(std::string_view sourceText);
static std::string MakeLinePath(std::string_view path, ShaderSourceLinePaths linePaths);
static void AppendLineDirective(std::string& outSource, std::uint32_t lineNumber, std::string_view linePath);

struct ShaderPreprocessContext final
{
	ShaderSourceLinePaths LinePaths = ShaderSourceLinePaths::Virtual;
	std::unordered_set<std::string> OncePathKeys;
	std::unordered_set<std::string> ActivePathKeys;
	std::map<std::string, std::string> Sources;
};

static void VisitFile(std::string_view filePath, const ShaderCompileRequest& request, ShaderPreprocessContext& context, std::string& outSource)
{
	const std::string pathKey = request.SourceMounts.get().CanonicalizeVirtualPath(filePath);

	const std::string& sourceText = ReadSourceFile(pathKey, request, context);

	if (ContainsPragmaOnce(sourceText) && !context.OncePathKeys.insert(pathKey).second)
	{
		return;
	}

	if (!context.ActivePathKeys.insert(pathKey).second)
	{
		throw Diagnostics::Error(std::format("Detected recursive shader include while preprocessing '{}'", pathKey));
	}

	const std::string linePath = MakeLinePath(pathKey, context.LinePaths);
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
			VisitFile(ResolveIncludePath(pathKey, includeSpec, request), request, context, outSource);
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

static const std::string& ReadSourceFile(const std::string& path, const ShaderCompileRequest& request, ShaderPreprocessContext& context)
{
	std::string contents = ReadSourceText(path, request);
	const auto [source, bInserted] = context.Sources.try_emplace(path, std::move(contents));
	if (!bInserted && source->second != contents)
	{
		throw Diagnostics::Error(std::format("Shader source '{}' changed while preprocessing.", path));
	}
	return source->second;
}

static std::string ReadSourceText(std::string_view virtualPath, const ShaderCompileRequest& request)
{
	const std::filesystem::path filePath = request.SourceMounts.get().ResolvePhysicalPath(virtualPath);
	std::vector<std::uint8_t> bytes;
	std::string fileError;
	if (!Files::TryReadAllBytes(filePath, bytes, fileError))
	{
		throw Diagnostics::Error(std::format("Failed to read shader source '{}' while preprocessing includes.", virtualPath));
	}

	return std::string(reinterpret_cast<const char*>(bytes.data()), bytes.size());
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

static std::string MakeLinePath(std::string_view path, ShaderSourceLinePaths linePaths)
{
	std::string linePath(linePaths == ShaderSourceLinePaths::RootRelative ? path.substr(1) : path);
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

static std::string ResolveIncludePath(std::string_view includerPath, std::string_view includePath, const ShaderCompileRequest& request)
{
	try
	{
		return request.SourceMounts.get().ResolveInclude(includerPath, includePath);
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

static std::string BuildShaderDefines(const ShaderCompileRequest& request)
{
	if (!IsShaderIdentifier(request.EntryPoint))
	{
		throw Diagnostics::Error("Shader entry point must be an ASCII identifier.");
	}
	std::string prefix;
	for (const std::string& define : request.Defines)
	{
		const std::size_t separator = define.find('=');
		const std::string_view name(define.data(), separator == std::string::npos ? define.size() : separator);
		const std::size_t parameters = name.find('(');
		const std::string_view identifier = name.substr(0, parameters);
		const std::string_view suffix = parameters == std::string_view::npos ? "" : name.substr(parameters);
		const bool bParameterList = !suffix.empty() && suffix.back() == ')';
		const bool bParameterTokens = std::ranges::all_of(
		    suffix,
		    [](unsigned char character)
		    {
			    const bool bLetter = (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z');
			    const bool bDigit = character >= '0' && character <= '9';
			    return bLetter || bDigit || std::string_view("_(),. \t").find(character) != std::string_view::npos;
		    });
		const bool bValidParameters = bParameterList && bParameterTokens;
		const bool bValidSuffix = suffix.empty() || bValidParameters;
		const bool bMacroName = IsShaderIdentifier(identifier) && bValidSuffix;
		const std::string_view value = separator == std::string::npos ? "1" : std::string_view(define).substr(separator + 1u);
		const bool bHasControl = std::ranges::any_of(value, [](char character) { return character == '\0' || character == '\r' || character == '\n'; });
		const std::size_t lastToken = value.find_last_not_of(" \t");
		const bool bContinuesLine = lastToken != std::string_view::npos && value[lastToken] == '\\';
		if (!bMacroName || bHasControl || bContinuesLine)
		{
			throw Diagnostics::Error("Shader define requires an identifier and a single-line replacement value.");
		}
		prefix += std::format("#ifdef {}\n#undef {}\n#endif\n#define {} {}\n", identifier, identifier, name, value);
	}
	return prefix;
}

static void VerifySourceSnapshot(const ShaderPreprocessContext& context, const ShaderCompileRequest& request)
{
	for (const auto& [path, contents] : context.Sources)
	{
		if (ReadSourceText(path, request) != contents)
		{
			throw Diagnostics::Error(std::format("Shader source '{}' changed while preprocessing.", path));
		}
	}
}

static ShaderSourceDependencies DescribeSourceDependencies(const ShaderPreprocessContext& context)
{
	ShaderSourceDependencies dependencies;
	dependencies.virtualPaths.reserve(context.Sources.size());
	std::string canonical;
	canonical.reserve(context.Sources.size() * 64);
	for (const auto& [path, contents] : context.Sources)
	{
		const auto hash = Hash::Fnv1a64(contents);
		canonical += std::to_string(path.size());
		canonical += ':';
		canonical += path;
		canonical += ';';
		canonical += std::to_string(hash == 0 ? Hash::kFnv64OffsetBasis : hash);
		canonical += ';';
		dependencies.virtualPaths.push_back(path);
	}
	const auto closureHash = Hash::Fnv1a64(canonical);
	dependencies.closureHash = closureHash == 0 ? Hash::kFnv64OffsetBasis : closureHash;
	return dependencies;
}

ShaderSourceDependencies PrepareShaderSource(ShaderCompileRequest& request, ShaderSourceLinePaths linePaths)
{
	std::string sourceText = BuildShaderDefines(request);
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
	ShaderPreprocessContext context{.LinePaths = linePaths};
	VisitFile(request.VirtualSourcePath, request, context, sourceText);
	VerifySourceSnapshot(context, request);

	ShaderSourceDependencies dependencies = DescribeSourceDependencies(context);
	request.SourceCode = std::move(sourceText);
	if (request.bEnableDebugInfo)
	{
		request.SourceFiles.reserve(context.Sources.size());
		for (auto& [path, contents] : context.Sources)
		{
			request.SourceFiles.push_back({.VirtualPath = path, .Contents = std::move(contents)});
		}
	}
	return dependencies;
}
