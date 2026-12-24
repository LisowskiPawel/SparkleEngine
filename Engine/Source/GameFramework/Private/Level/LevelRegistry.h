#pragma once

#include "Level/LevelAsset.h"

#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

class LevelRegistry final
{
public:
	explicit LevelRegistry(const std::filesystem::path& projectRoot);

	LevelAsset* FindLevel(std::string_view name);

	std::vector<std::string> GetLevelNames() const;

private:
	void LoadLevelFile(const std::filesystem::path& path);
	std::map<std::string, LevelAsset, std::less<>> m_levels;
};
