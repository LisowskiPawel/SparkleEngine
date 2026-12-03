#include "PCH.h"
#include "Level/LevelAsset.h"

#include <utility>

LevelAsset::LevelAsset(LevelDesc levelDesc, std::filesystem::path sourcePath) :
    m_levelDesc(std::move(levelDesc)),
    m_sourcePath(std::move(sourcePath))
{
}

LevelAsset::~LevelAsset() = default;

void LevelAsset::AcceptSavedDocument(LevelDesc description) noexcept
{
	m_levelDesc = std::move(description);
}
