#pragma once

#include <string>

#include <Geode/binding/GJGameLevel.hpp>

namespace blitz
{
// The id profiles and the session log know a level by:
// the online id, or the editor id of a local level. Empty without a level.
std::string getLevelKey(GJGameLevel *level);

} // namespace blitz
