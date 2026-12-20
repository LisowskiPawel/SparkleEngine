#pragma once

#include <DirectXMath.h>

#include <ostream>
#include <string>
#include <string_view>

namespace LevelParsing
{
	float ParseFloat(std::string_view text, std::string_view field);
	DirectX::XMFLOAT3 ParseFloat3(std::string_view text, std::string_view field);
	bool ParseBool(std::string_view text, std::string_view field);

	void ReadValue(std::string_view text, std::string_view field, float& value);
	void ReadValue(std::string_view text, std::string_view field, DirectX::XMFLOAT3& value);
	void ReadValue(std::string_view text, std::string_view field, bool& value);
	void ReadValue(std::string_view text, std::string_view field, std::string& value);

	void WriteValue(std::ostream& output, const DirectX::XMFLOAT3& value, std::string_view separator = ", ");
	void WriteValue(std::ostream& output, bool value);
	void WriteValue(std::ostream& output, float value);
	void WriteValue(std::ostream& output, std::string_view value);

	struct LevelFieldReader final
	{
		std::string_view Key;
		std::string_view Text;
		std::string_view DiagnosticKey = Key;
		bool bRead = false;

		template <typename Value> void operator()(std::string_view name, Value& value)
		{
			if (Key == name)
			{
				ReadValue(Text, DiagnosticKey, value);
				bRead = true;
			}
		}
	};

	struct LevelFieldWriter final
	{
		std::ostream& Output;
		std::string_view Prefix{};

		template <typename Value> void operator()(std::string_view name, const Value& value) const
		{
			Output << Prefix << name << " = ";
			WriteValue(Output, value);
			Output << '\n';
		}
	};
}
