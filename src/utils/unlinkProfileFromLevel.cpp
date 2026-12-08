#include "unlinkProfileFromLevel.hpp"
#include "./getLevelKey.hpp"
#include "../store/GlobalStore.hpp"

namespace blitz
{
void unlinkProfileFromLevel(const Profile &profile, const std::string &levelId)
{
  std::string key = levelId + "-" + profile.id;
  Mod::get()->setSavedValue<std::string>(key, "");

  GlobalStore::get()->invalidateLevelLinks();
}

void unlinkProfileFromLevel(const Profile &profile, GJGameLevel *level)
{
  if (!level)
    return;

  unlinkProfileFromLevel(profile, getLevelKey(level));
}

} // namespace blitz
