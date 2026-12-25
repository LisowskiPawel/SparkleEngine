// The compiler backend: turns one compile job into verified code and reflection, plus debug evidence when asked.

#include "Compiler/Dxc/DxcCompiler.h"

#include "Compiler/Dxil/DxilReflectionExtractor.h"
#include "Compiler/SpirV/SpirVDisassembler.h"
#include "Compiler/SpirV/SpirVReflectionExtractor.h"
#include "Compiler/Dxc/DxcArguments.h"
#include "Compiler/Dxc/DxcIncludeHandler.h"
#include "Cooking/ShaderCookSettings.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Compiler/ShaderParameterStructVerifier.h"

#include <algorithm>
#include <format>
#include <iterator>

namespace DxcCompilation
{
	static void RequireSuccess(HRESULT status, std::string_view operation)
	{
		if (FAILED(status))
		{
			throw Diagnostics::Error(std::format("DXC could not {} (HRESULT {:#010x}).", operation, static_cast<std::uint32_t>(status)));
		}
	}

	static std::vector<std::uint8_t> ReadBytes(IDxcResult& result, DXC_OUT_KIND kind, IDxcBlobWide** name = nullptr)
	{
		Microsoft::WRL::ComPtr<IDxcBlob> blob;
		RequireSuccess(result.GetOutput(kind, IID_PPV_ARGS(&blob), name), "return a requested binary output");
		const auto* bytes = static_cast<const std::uint8_t*>(blob->GetBufferPointer());
		return {bytes, bytes + blob->GetBufferSize()};
	}

	static std::string ReadText(IDxcResult& result, DXC_OUT_KIND kind)
	{
		Microsoft::WRL::ComPtr<IDxcBlobUtf8> text;
		RequireSuccess(result.GetOutput(kind, IID_PPV_ARGS(&text), nullptr), "return a requested text output");
		return {text->GetStringPointer(), text->GetStringLength()};
	}

	static std::string DisassembleDxil(IDxcCompiler3& compiler, std::span<const std::uint8_t> code)
	{
		const DxcBuffer buffer{.Ptr = code.data(), .Size = code.size(), .Encoding = 0};
		Microsoft::WRL::ComPtr<IDxcResult> result;
		RequireSuccess(compiler.Disassemble(&buffer, IID_PPV_ARGS(&result)), "disassemble DXIL");
		return ReadText(*result.Get(), DXC_OUT_DISASSEMBLY);
	}

	static Microsoft::WRL::ComPtr<IDxcResult> RunCompiler(IDxcCompiler3& compiler, const ShaderCompileJob& job, IDxcIncludeHandler& includes)
	{
		std::vector<std::wstring> arguments;
		const std::vector<std::string> dxcArguments = BuildDxcArguments(job);
		std::ranges::transform(dxcArguments, std::back_inserter(arguments), [](const std::string& argument) { return Strings::ToWide(argument); });
		const std::wstring sourceName = Strings::ToWide(job.Shader.Registration.ShaderName);
		// Virtual paths start at the root, so the root is their include directory.
		arguments.insert(arguments.end(), {L"-I", L"/", sourceName});
		std::vector<LPCWSTR> pointers;
		std::ranges::transform(arguments, std::back_inserter(pointers), &std::wstring::c_str);

		const DxcBuffer source{.Ptr = job.Source.data(), .Size = job.Source.size(), .Encoding = DXC_CP_UTF8};
		Microsoft::WRL::ComPtr<IDxcResult> result;
		const HRESULT started = compiler.Compile(&source, pointers.data(), static_cast<UINT32>(pointers.size()), &includes, IID_PPV_ARGS(&result));
		RequireSuccess(started, "start a compile");
		return result;
	}

	static ShaderReflection ReadReflection(IDxcResult& output, const ShaderCompileJob& job, std::vector<std::uint8_t>& bytecode)
	{
		if (!IsDxilTarget(job.Target))
		{
			return NormalizeAndReflectSpirV(bytecode, job.DescriptorBindings);
		}
		const std::vector<std::uint8_t> payload = ReadBytes(output, DXC_OUT_REFLECTION);
		return ExtractDxilReflection(payload, job.Shader.Registration);
	}

	static void ReadDebugArtifacts(IDxcCompiler3& compiler, IDxcResult& output, ShaderTarget target, ShaderCompileResult& result)
	{
		if (!IsDxilTarget(target))
		{
			result.Disassembly = DisassembleSpirV(result.Bytecode);
			return;
		}
		// Debuggers look up symbols by the hash name embedded in the runtime container.
		Microsoft::WRL::ComPtr<IDxcBlobWide> name;
		result.Symbols = ReadBytes(output, DXC_OUT_PDB, &name);
		result.SymbolName = Strings::ToNarrow({name->GetStringPointer(), name->GetStringLength()});
		result.Disassembly = DisassembleDxil(compiler, result.Bytecode);
	}
}

using namespace DxcCompilation;

ShaderCompileResult CompileShader(const ShaderCompileJob& job, ShaderSourceSnapshot& sources)
{
	Microsoft::WRL::ComPtr<IDxcCompiler3> compiler;
	RequireSuccess(DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&compiler)), "create a compiler");
	Microsoft::WRL::ComPtr<IDxcUtils> utils;
	RequireSuccess(DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&utils)), "create its utilities");
	const auto includes = Microsoft::WRL::Make<DxcIncludeHandler>(*utils.Get(), sources);
	const Microsoft::WRL::ComPtr<IDxcResult> output = RunCompiler(*compiler.Get(), job, *includes.Get());
	HRESULT status = E_FAIL;
	RequireSuccess(output->GetStatus(&status), "report the compile status");
	ShaderCompileResult result{.Dependencies = includes->GetDependencies(), .CompilerOutput = ReadText(*output.Get(), DXC_OUT_ERRORS)};
	if (FAILED(status))
	{
		throw Diagnostics::Error(std::format("DXC compile failed for {}.\n{}", DescribeShaderCompileJob(job), result.CompilerOutput));
	}

	result.Bytecode = ReadBytes(*output.Get(), DXC_OUT_OBJECT);
	result.Reflection = ReadReflection(*output.Get(), job, result.Bytecode);
	VerifyCookedShaderParameters(job, result.Reflection);
	if (job.Settings.bEnableDebugInfo)
	{
		ReadDebugArtifacts(*compiler.Get(), *output.Get(), IsDxilTarget(job.Target), result);
	}
	return result;
}
