#pragma once

#include "GameFramework/Public/Level/LevelDesc.h"

#include <filesystem>
#include <string_view>

class LevelAsset final
{
public:
	LevelAsset(LevelDesc levelDesc, std::filesystem::path sourcePath = {});
	~LevelAsset();

	LevelAsset(const LevelAsset&) = delete;
	LevelAsset& operator=(const LevelAsset&) = delete;
	LevelAsset(LevelAsset&&) = delete;
	LevelAsset& operator=(LevelAsset&&) = delete;

	std::string_view GetName() const noexcept { return m_levelDesc.name; }

	const LevelDesc& GetDescription() const noexcept { return m_levelDesc; }

	bool HasSourceDocument() const noexcept { return !m_sourcePath.empty(); }

	const std::filesystem::path& GetSourcePath() const noexcept { return m_sourcePath; }


	void AcceptSavedDocument(LevelDesc description) noexcept;

private:
	LevelDesc m_levelDesc;
	std::filesystem::path m_sourcePath;
};
