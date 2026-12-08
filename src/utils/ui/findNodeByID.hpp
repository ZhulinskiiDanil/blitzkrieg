#pragma once

#include <string_view>

#include <Geode/Geode.hpp>

namespace blitz
{
// Finds a node by its Node IDs id anywhere under root.
// A missing node is logged with the name of the layer that needed it,
// the caller only has to check the result.
cocos2d::CCNode *findNodeByID(
    cocos2d::CCNode *root,
    std::string_view id,
    std::string_view owner);

} // namespace blitz
