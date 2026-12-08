#include "getLevelKey.hpp"

#include <Geode/Geode.hpp>
#include <cvolton.level-id-api/EditorIDs.hpp>

namespace blitz
{
std::string getLevelKey(GJGameLevel *level)
{
  if (!level)
    return {};

  if (level->m_levelID)
    return geode::utils::numToString(level->m_levelID.value());

  return geode::utils::numToString(EditorIDs::getID(level));
}

} // namespace blitz
