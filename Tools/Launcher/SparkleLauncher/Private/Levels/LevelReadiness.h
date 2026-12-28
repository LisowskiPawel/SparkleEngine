// Determines whether a level can open or needs source files or cooked content.

#pragma once

#include <cstdint>
#include <filesystem>
#include <string_view>

struct LauncherLevel;

enum class LevelReadiness : std::uint8_t
{
	Ready,
	SyncRequired,
	CookRequired,
	Unavailable
};

struct LevelStatus final
{
	LevelReadiness Readiness;
	std::uintmax_t DownloadBytes = 0;
	bool bNeedsLocalFiles = false;
};

LevelStatus GetLevelStatus(const LauncherLevel& level, const std::filesystem::path& cooked, bool bSharedContentReady, bool bCanSync);
bool HasPreparedSharedContent(const std::filesystem::path& cooked, std::string_view graphicsApi);
bool HasPreparedLevelScene(const std::filesystem::path& cooked, const LauncherLevel& level);
