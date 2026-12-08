#include "Settings.hpp"

#include <Geode/Geode.hpp>

namespace blitz
{
using namespace geode::prelude;

namespace
{
  struct Cache
  {
    bool speedhackDetection = true;
    bool ignorePracticeMode = false;
    bool coverageRunAssignment = false;
    bool disableRunNotifications = false;
    bool disableRunNotificationSound = false;

    Cache()
    {
      track("enable-speedhack-detection", speedhackDetection);
      track("ignore-practice-mode", ignorePracticeMode);
      track("coverage-run-assignment", coverageRunAssignment);
      track("disable-run-notifications", disableRunNotifications);
      track("disable-run-notification-sound", disableRunNotificationSound);
    }

    // Reads the value now and keeps it in sync, the cache lives until the game closes
    void track(const char *key, bool &value)
    {
      value = Mod::get()->getSettingValue<bool>(key);

      listenForSettingChanges<bool>(
          key,
          [&value](bool changed)
          {
            value = changed;
          });
    }
  };

  Cache &cache()
  {
    static Cache instance;
    return instance;
  }
}

namespace settings
{
  bool isSpeedhackDetectionEnabled()
  {
    return cache().speedhackDetection;
  }

  bool isPracticeModeIgnored()
  {
    return cache().ignorePracticeMode;
  }

  bool isCoverageRunAssignmentEnabled()
  {
    return cache().coverageRunAssignment;
  }

  bool areRunNotificationsDisabled()
  {
    return cache().disableRunNotifications;
  }

  bool isRunNotificationSoundDisabled()
  {
    return cache().disableRunNotificationSound;
  }
}

} // namespace blitz
