#pragma once

#include <string>
#include "ProfileData.hpp"

namespace blitz
{
struct Profile
{
  std::string id;
  std::string profileName;
  std::string discordWebhookForRunNotifications;

  bool discordWebhookForRunNotificationsEnabled = false;

  ProfileData data;
};

} // namespace blitz
