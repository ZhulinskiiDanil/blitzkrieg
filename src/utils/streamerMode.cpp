#include "streamerMode.hpp"

#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>

#include "maskName.hpp"
#include "../events/ProfilesChangedEvent.hpp"
#include "../events/SessionChangedEvent.hpp"

namespace blitz
{
using namespace geode::prelude;

namespace
{
  const char *SETTING_KEY = "enable-streamer-mode";
}

namespace streamer
{
  bool isEnabled()
  {
    return Mod::get()->getSettingValue<bool>(SETTING_KEY);
  }

  std::string displayName(std::string_view name)
  {
    if (name.empty() || !isEnabled())
      return std::string(name);

    return maskName(name);
  }
}

// The mod settings open on top of the Blitzkrieg popup. Lists that are already
// on the screen are rebuilt, so the names follow the switch right away
$on_mod(Loaded)
{
  listenForSettingChanges<bool>(
      SETTING_KEY,
      [](bool)
      {
        queueInMainThread(
            []()
            {
              ProfilesChangedEvent().send();
              SessionChangedEvent().send();
            });
      });
}

} // namespace blitz
