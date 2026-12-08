#include "../GlobalStore.hpp"
#include "../../utils/getLevelKey.hpp"

namespace blitz
{
using namespace geode::prelude;

Profile *GlobalStore::getProfileById(const std::string &profileId)
{
  auto it = std::find_if(m_profiles.begin(), m_profiles.end(),
                         [&](const Profile &p)
                         {
                           return p.id == profileId;
                         });

  if (it != m_profiles.end())
  {
    return &(*it);
  }

  return nullptr;
}

Profile *GlobalStore::getProfileByLevel(GJGameLevel *level)
{
  if (!level)
    return {};

  std::string levelId = getLevelKey(level);
  return getProfileByLevel(levelId);
}

Profile *GlobalStore::getProfileByLevel(std::string const &levelId)
{
  if (auto it = m_levelLinks.find(levelId); it != m_levelLinks.end())
    return it->second.empty() ? nullptr : getProfileById(it->second);

  // ! The first lookup of a level reads the saved links
  Profile *linked = nullptr;

  for (auto &profile : m_profiles)
  {
    std::string key = levelId + "-" + profile.id;
    auto savedStr = Mod::get()->getSavedValue<std::string>(key);

    if (!savedStr.empty())
    {
      linked = &profile;
      break;
    }
  }

  m_levelLinks[levelId] = linked ? linked->id : std::string();
  return linked;
}

void GlobalStore::invalidateLevelLinks() const
{
  m_levelLinks.clear();
}

Range GlobalStore::getCurrentRange(std::string const &profileId)
{
  const float eps = 0.01f;
  Range *maxRange = nullptr;
  int currentStage = 0;

  for (auto &profile : m_profiles)
  {
    if (profile.id != profileId)
      continue;

    for (auto &stage : profile.data.stages)
    {
      if (stage.checked)
        continue;

      if (currentStage == 0)
        currentStage = stage.stage;
      else
        break;

      for (auto &range : stage.ranges)
      {
        if (range.consider && !range.checked && std::abs(range.from - runStart) < eps)
        {
          if (!maxRange || range.from > maxRange->from)
          {
            maxRange = &range;
          }
        }
      }
    }
  }

  if (maxRange)
    return *maxRange;

  return {};
}

} // namespace blitz
