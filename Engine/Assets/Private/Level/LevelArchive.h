#pragma once

#include <DirectXMath.h>

#include <string>
#include <string_view>

namespace LevelParsing
{
	// Serializes named fields in either direction, in the role of Unreal's FArchive. A section lists its
	// fields once: loading fills the field that matches the current line and saving appends every field.
	class LevelArchive final
	{
	public:
		LevelArchive(std::string_view key, std::string_view text) noexcept;
		explicit LevelArchive(std::string& output) noexcept;

		bool IsLoading() const noexcept { return m_output == nullptr; }

		bool IsFieldRecognized() const noexcept { return m_bRecognized; }

		std::string_view GetKey() const noexcept { return m_key; }

		// Consumes a line that is a keyed record instead of a named field.
		std::string_view ReadRecord() noexcept;
		// Absent values are empty and stay out of the document.
		void WriteField(std::string_view name, std::string_view text);

		// Qualifies the following fields, such as "PointLight0" for "PointLight0Range".
		void SetPrefix(std::string_view prefix) { m_prefix = prefix; }

		void Serialize(std::string_view name, float& value);
		void Serialize(std::string_view name, bool& value);
		void Serialize(std::string_view name, std::string& value);
		void Serialize(std::string_view name, DirectX::XMFLOAT3& value);

	private:
		bool SelectField(std::string_view name) noexcept;

		std::string_view m_key;
		std::string_view m_text;
		std::string m_prefix;
		std::string* m_output = nullptr;
		bool m_bRecognized = false;
	};

	float ParseFloat(std::string_view text, std::string_view field);
	DirectX::XMFLOAT3 ParseFloat3(std::string_view text, std::string_view field);
	bool ParseBool(std::string_view text, std::string_view field);
	std::uint32_t ParseIndex(std::string_view text, std::string_view field);
	std::string FormatFloat3(const DirectX::XMFLOAT3& value);
}
