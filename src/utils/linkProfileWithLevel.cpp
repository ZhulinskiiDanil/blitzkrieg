#include "linkProfileWithLevel.hpp"
#include "./unlinkProfileFromLevel.hpp"
#include "../store/GlobalStore.hpp"
#include "./getLevelKey.hpp"

namespace blitz
{
void linkProfileWithLevel(const Profile &profile, GJGameLevel *level)
{
  if (!level)
    return;

  std::string levelId = getLevelKey(level);

  // Unlink all profile(s) from current level
  for (const auto &p : GlobalStore::get()->getProfiles())
  {
    unlinkProfileFromLevel(p, levelId);
  }

  // Link new profile
  std::string key = levelId + "-" + profile.id;
  Mod::get()->setSavedValue(key, profile.id);

  GlobalStore::get()->invalidateLevelLinks();
}

} // namespace blitz
