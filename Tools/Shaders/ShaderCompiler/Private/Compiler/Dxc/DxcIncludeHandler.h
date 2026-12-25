// Resolves a compile's includes from the cook's consistent sources and tracks which files the shader depends on.

#pragma once

#include "Compiler/ShaderSourceSnapshot.h"

#include <Windows.h>
#include <ObjIdl.h> // IWYU pragma: keep
#include <dxcapi.h>
#include <wrl/client.h>
#include <wrl/implements.h>

#include <set>
#include <string>

class DxcIncludeHandler final : public Microsoft::WRL::RuntimeClass<Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>, IDxcIncludeHandler>
{
public:
	DxcIncludeHandler(IDxcUtils& utils, ShaderSourceSnapshot& sources);

	HRESULT STDMETHODCALLTYPE LoadSource(LPCWSTR filename, IDxcBlob** source) override;

	const std::set<std::string>& GetDependencies() const noexcept { return m_dependencies; }

private:
	Microsoft::WRL::ComPtr<IDxcUtils> m_utils;
	ShaderSourceSnapshot& m_sources;
	std::set<std::string> m_dependencies;
};
