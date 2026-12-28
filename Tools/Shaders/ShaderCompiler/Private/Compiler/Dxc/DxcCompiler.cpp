// The compiler backend: turns one compile job into verified code and reflection, plus debug evidence when asked.

#include "Compiler/ShaderCompileJob.h"

#include "Compiler/ShaderSourceSnapshot.h"
#include "Cooking/ShaderCookSettings.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <Windows.h>
#include <ObjIdl.h> // IWYU pragma: keep
#include <dxcapi.h>
#include <spirv-tools/libspirv.hpp>
#include <wrl/client.h>
#include <wrl/implements.h>

#include <algorithm>
#include <cstring>
#include <format>
#include <iterator>

using Microsoft::WRL::ComPtr;

// Resolves a compile's includes from the cook's consistent sources and tracks which files the shader depends on.
class DxcIncludeHandler final : public Microsoft::WRL::RuntimeClass<Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>, IDxcIncludeHandler>
{
public:
	DxcIncludeHandler(IDxcUtils& utils, ShaderSourceSnapshot& sources) :
		m_utils(&utils),
		m_sources(sources)
	{
	}

	HRESULT STDMETHODCALLTYPE LoadSource(LPCWSTR filename, IDxcBlob** source) override
	{
		std::string path = Strings::ToNarrow(filename);
		std::ranges::replace(path, '\\', '/');

		// DXC marks rooted includes as relative to the current directory.
		const bool bStartsWith = path.starts_with("./");
		if (bStartsWith)
		{
			path.erase(0, 1);
		}

		try
		{
			const std::string& text = m_sources.Read(path);
			ComPtr<IDxcBlobEncoding> blob;
			auto* const textData = text.data();
			const HRESULT created = m_utils->CreateBlobFromPinned(textData, static_cast<UINT32>(text.size()), DXC_CP_UTF8, &blob);
			*source = blob.Detach();
			m_dependencies.insert(std::move(path));
			return created;
		}
		catch (const Diagnostics::Error&)
		{
			// DXC tries the including directory first and reports the include when no candidate exists.
			auto resolvedSource = HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
			return resolvedSource;
		}
	}

	const std::set<std::string>& GetDependencies() const noexcept { return m_dependencies; }

private:
	ComPtr<IDxcUtils> m_utils;
	ShaderSourceSnapshot& m_sources;
	std::set<std::string> m_dependencies;
};

static void RequireSuccess(HRESULT status, std::string_view operation)
{
	const bool bStatusFailed = FAILED(status);
	if (bStatusFailed)
	{
		const auto message = std::format("DXC could not {} (HRESULT {:#010x}).", operation, static_cast<std::uint32_t>(status));
		throw Diagnostics::Error(message);
	}
}

static std::vector<std::uint8_t> ReadBytes(IDxcResult& result, DXC_OUT_KIND kind, IDxcBlobWide** name = nullptr)
{
	ComPtr<IDxcBlob> blob;
	const auto outputResult = result.GetOutput(kind, IID_PPV_ARGS(&blob), name);
	RequireSuccess(outputResult, "return a requested binary output");

	const auto bytecode = blob->GetBufferPointer();
	const auto* bytes = static_cast<const std::uint8_t*>(bytecode);
	std::vector<std::uint8_t> resolvedBytes = {bytes, bytes + blob->GetBufferSize()};
	return resolvedBytes;
}

static std::string ReadText(IDxcResult& result, DXC_OUT_KIND kind)
{
	ComPtr<IDxcBlobUtf8> text;
	const auto textResult = result.GetOutput(kind, IID_PPV_ARGS(&text), nullptr);
	RequireSuccess(textResult, "return a requested text output");

	std::string resolvedText = {text->GetStringPointer(), text->GetStringLength()};
	return resolvedText;
}

static std::string DisassembleDxil(IDxcCompiler3& compiler, std::span<const std::uint8_t> code)
{
	const DxcBuffer buffer{.Ptr = code.data(), .Size = code.size(), .Encoding = 0};
	ComPtr<IDxcResult> result;
	const auto disassembleResult = compiler.Disassemble(&buffer, IID_PPV_ARGS(&result));
	RequireSuccess(disassembleResult, "disassemble DXIL");

	auto disassembleDxil = ReadText(*result.Get(), DXC_OUT_DISASSEMBLY);
	return disassembleDxil;
}

static std::string DisassembleSpirV(std::span<const std::uint8_t> bytecode)
{
	// The native decoder requires aligned words, while compiler results own bytes.
	std::vector<std::uint32_t> words(bytecode.size() / sizeof(std::uint32_t));
	auto* const wordsData = words.data();
	auto* const bytecodeData = bytecode.data();
	std::memcpy(wordsData, bytecodeData, words.size() * sizeof(std::uint32_t));

	std::string diagnostic;
	spvtools::SpirvTools tools(SPV_ENV_UNIVERSAL_1_6);
	tools.SetMessageConsumer([&diagnostic](spv_message_level_t, const char*, const spv_position_t&, const char* message) { diagnostic = message; });

	std::string disassembly;
	const bool bDisassembled = tools.Disassemble(words, &disassembly, SPV_BINARY_TO_TEXT_OPTION_INDENT | SPV_BINARY_TO_TEXT_OPTION_FRIENDLY_NAMES);
	if (!bDisassembled)
	{
		throw Diagnostics::Error("SPIR-V disassembly failed: " + diagnostic);
	}

	return disassembly;
}

static ComPtr<IDxcResult> RunCompiler(IDxcCompiler3& compiler, const ShaderCompileJob& job, IDxcIncludeHandler& includes)
{
	std::vector<std::wstring> arguments;
	const std::vector<std::string> dxcArguments = BuildDxcArguments(job);
	std::ranges::transform(
		dxcArguments,
		std::back_inserter(arguments),
		[](const std::string& argument)
		{
			auto result = Strings::ToWide(argument);
			return result;
		});

	const std::wstring sourceName = Strings::ToWide(job.Shader.Registration.ShaderName);

	// Virtual paths start at the root, so the root is their include directory.
	arguments.insert(arguments.end(), {L"-I", L"/", sourceName});

	std::vector<LPCWSTR> pointers;
	std::ranges::transform(arguments, std::back_inserter(pointers), &std::wstring::c_str);

	const DxcBuffer source{.Ptr = job.Source.data(), .Size = job.Source.size(), .Encoding = DXC_CP_UTF8};
	ComPtr<IDxcResult> result;
	auto* const pointersData = pointers.data();
	const HRESULT started = compiler.Compile(&source, pointersData, static_cast<UINT32>(pointers.size()), &includes, IID_PPV_ARGS(&result));
	RequireSuccess(started, "start a compile");
	return result;
}

static ShaderReflection ReadReflection(IDxcResult& output, const ShaderCompileJob& job, std::vector<std::uint8_t>& bytecode)
{
	const bool bIsDxilTarget = IsDxilTarget(job.Target);
	if (!bIsDxilTarget)
	{
		auto reflection = NormalizeAndReflectSpirV(bytecode, job.DescriptorBindings);
		return reflection;
	}

	const std::vector<std::uint8_t> payload = ReadBytes(output, DXC_OUT_REFLECTION);
	auto reflection = ExtractDxilReflection(payload, job.Shader.Registration);
	return reflection;
}

static void ReadDebugArtifacts(IDxcCompiler3& compiler, IDxcResult& output, ShaderTarget target, ShaderCompileResult& result)
{
	const bool bIsDxilTarget = IsDxilTarget(target);
	if (!bIsDxilTarget)
	{
		result.Disassembly = DisassembleSpirV(result.Bytecode);
		return;
	}

	// Debuggers look up symbols by the hash name embedded in the runtime container.
	ComPtr<IDxcBlobWide> name;
	result.Symbols = ReadBytes(output, DXC_OUT_PDB, &name);
	result.SymbolName = Strings::ToNarrow({name->GetStringPointer(), name->GetStringLength()});
	result.Disassembly = DisassembleDxil(compiler, result.Bytecode);
}

ShaderCompileResult CompileShader(const ShaderCompileJob& job, ShaderSourceSnapshot& sources)
{
	ComPtr<IDxcCompiler3> compiler;
	const auto dxcCreateInstanceResult = DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&compiler));
	RequireSuccess(dxcCreateInstanceResult, "create a compiler");

	ComPtr<IDxcUtils> utils;
	const auto utilityResult = DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&utils));
	RequireSuccess(utilityResult, "create its utilities");

	const auto includes = Microsoft::WRL::Make<DxcIncludeHandler>(*utils.Get(), sources);
	const ComPtr<IDxcResult> output = RunCompiler(*compiler.Get(), job, *includes.Get());

	HRESULT status = E_FAIL;
	const auto statusResult = output->GetStatus(&status);
	RequireSuccess(statusResult, "report the compile status");

	ShaderCompileResult result{.Dependencies = includes->GetDependencies(), .CompilerOutput = ReadText(*output.Get(), DXC_OUT_ERRORS)};
	const bool bStatusFailed = FAILED(status);
	if (bStatusFailed)
	{
		const auto jobDescription = DescribeShaderCompileJob(job);
		const std::string message = std::format("DXC compile failed for {}.\n{}", jobDescription, result.CompilerOutput);
		throw Diagnostics::Error(message);
	}

	result.Bytecode = ReadBytes(*output.Get(), DXC_OUT_OBJECT);
	result.Reflection = ReadReflection(*output.Get(), job, result.Bytecode);
	VerifyCookedShaderParameters(job, result.Reflection);

	if (job.Settings.bEnableDebugInfo)
	{
		ReadDebugArtifacts(*compiler.Get(), *output.Get(), job.Target, result);
	}

	return result;
}
