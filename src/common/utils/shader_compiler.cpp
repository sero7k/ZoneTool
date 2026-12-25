#include "win_include.hpp"
#include "shader_compiler.hpp"

#include <d3dcompiler.h>

#include <format>
#include <stdexcept>

namespace utils::shader_compiler
{
	namespace
	{
		template <typename Function>
		Function get_function(const char* name)
		{
			static const auto library = LoadLibraryW(L"d3dcompiler_47.dll");
			if (!library)
			{
				throw std::runtime_error("cannot load d3dcompiler_47.dll");
			}

			const auto function = reinterpret_cast<Function>(GetProcAddress(library, name));
			if (!function)
			{
				throw std::runtime_error(std::format("d3dcompiler_47.dll has no {}", name));
			}

			return function;
		}

		std::string blob_string(ID3DBlob* blob)
		{
			return blob ? std::string(static_cast<const char*>(blob->GetBufferPointer()), blob->GetBufferSize()) : std::string{};
		}
	}

	std::string compile(const std::string_view source, const char* name, const char* entry, const char* profile)
	{
		ID3DBlob* code{};
		ID3DBlob* errors{};
		const auto result = get_function<pD3DCompile>("D3DCompile")(source.data(), source.size(), name, nullptr, nullptr, entry, profile,
			D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors);

		const auto error_text = blob_string(errors);
		if (errors)
		{
			errors->Release();
		}

		if (FAILED(result))
		{
			throw std::runtime_error(std::format("cannot compile shader \"{}\": {}", name, error_text));
		}

		auto bytecode = blob_string(code);
		code->Release();
		return bytecode;
	}

	bool is_valid(const std::string_view bytecode)
	{
		ID3DBlob* text{};
		const auto result = get_function<pD3DDisassemble>("D3DDisassemble")(bytecode.data(), bytecode.size(), 0, nullptr, &text);
		if (text)
		{
			text->Release();
		}

		return SUCCEEDED(result);
	}
}
