#include "findNodeByID.hpp"

namespace blitz
{
cocos2d::CCNode *findNodeByID(
    cocos2d::CCNode *root,
    std::string_view id,
    std::string_view owner)
{
  auto *node = root ? root->getChildByIDRecursive(id) : nullptr;

  if (!node)
    geode::log::warn("{}: node '{}' was not found", owner, id);

  return node;
}

} // namespace blitz
