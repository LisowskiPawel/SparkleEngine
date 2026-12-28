// Reads and writes the named fields of a level document, so a section states its fields once for both directions.

#pragma once

#include "Assets/Public/Level/LevelDesc.h"

#include <DirectXMath.h>

#include <cstdint>
#include <optional>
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

		bool IsLoading() const noexcept
		{
			const bool bLoading = m_output == nullptr;
			return bLoading;
		}

		bool IsFieldRecognized() const noexcept { return m_bRecognized; }

		std::string_view GetKey() const noexcept { return m_key; }

		// Reads the index out of a key such as "PointLight0Range" and qualifies the following fields with its "PointLight0".
		// A key of another kind returns nothing.
		std::optional<std::uint32_t> SelectIndexedEntry(std::string_view kind);

		// Consumes a line that is a keyed record instead of a named field.
		std::string_view ReadRecord() noexcept;

		// Absent values are empty and stay out of the document.
		void WriteField(std::string_view name, std::string_view text);

		// Qualifies the following fields, such as "PointLight0" for "PointLight0Range".
		void SetPrefix(std::string_view prefix) { m_prefix = prefix; }

		void Serialize(std::string_view name, float& value);
		void Serialize(std::string_view name, bool& bValue);
		void Serialize(std::string_view name, std::uint32_t& value);
		void Serialize(std::string_view name, std::string& value);
		void Serialize(std::string_view name, DirectX::XMFLOAT3& value);

	private:
		// Saving writes the text. Loading returns true when the current line holds the named field.
		bool SerializeText(std::string_view name, std::string_view text);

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

	// The sections large enough to have their own files.
	void SerializeCameras(LevelArchive& archive, LevelDesc& level);
	void ValidateCameras(const LevelDesc& level);

	void SerializeLights(LevelArchive& archive, LevelDesc& level);
	void ValidateLights(const LevelDesc& level);

	void SerializeObjects(LevelArchive& archive, LevelDesc& level);
	void ValidateObjects(LevelDesc& level);
}
